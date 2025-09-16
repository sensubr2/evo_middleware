
/***************************************************************************
						XPushPage.h : header file
****************************************************************************/

#if !defined (PROJECT_WITHOUT_XPUSH)
#if !defined(AFX_XPUSHPAGE_H__75885CA1_7124_499C_B8CF_29445C2807A7__INCLUDED_)
#define AFX_XPUSHPAGE_H__75885CA1_7124_499C_B8CF_29445C2807A7__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


#define X_UNINITIALIZED 10
#define WM_MSG (WM_USER+1)
#define WM_REFRESH (WM_USER+2)


extern "C" {
#include "xapp.h"
}

#include "signup_hdr_props.h"
#include "mylist_ctrl.h"



/************************************************************************

               CTempPage class definition

************************************************************************/


class CTempPage : public CPropertyPage
{
	public:
  
	CTempPage(int i) : CPropertyPage(i){};
   
	virtual void displayOneIteam(CListCtrl *listCtrl, int propNum,int col,int lineNo) = 0;
	virtual void displayMsg(char *msg)=0;
	virtual void changeDispMode(int *choosenProps,int listNum) = 0;
	virtual XSIGNUP_HANDLE *FindSignupRecToUpdate (int index) = 0;

	
	hdrProps *props;


};

//=======================================================================
//=======================================================================
#include "signup_add_dlg.h"
#include "signup_update_dlg.h"
#include "signup_check_secondary_props_dlg.h"
#include "signup_crid_list.h"
#include "color_edit.h"
#include "color_static_st.h"
#include "hscroll_list_box.h"
//=======================================================================
//types defenitions
//=======================================================================

typedef enum
{
	REFRESH_THREAD_ALIVE,
	REFRESH_THREAD_KILL
} ThreadFlag;
   
#define MAX_TITLES  40  /*max No.of primary titles*/

/************************************************************************
                CXPushPage dialog class definition
************************************************************************/

class CXPushPage : public CTempPage
{
	DECLARE_DYNCREATE(CXPushPage)

// Construction
public:
	
	friend class SignupAddDlg;

	static DWORD WINAPI SignupPrimaryBackGroundUpdater ( LPVOID lpParam );
	
	CXPushPage();
	~CXPushPage();
    	
	void displayOneIteam(CListCtrl *listCtrl, int propNum,int col,int lineNo);
	void changeDispMode(int *choosenProps,int listNum) ;
	XSIGNUP_HANDLE *FindSignupRecToUpdate (int index);
	void displayMsg(char *msg) ;
	bool first;
	void GetsignupListHandle ( XSIGNUP_LIST_HANDLE * handle ) ;
	XSTATUS SetProps(XSIGNUP_HANDLE signup_handle, char *crid);
	void GetSelectedCrid(XPUSH_CRID* crid);

    CColorEdit m_editColor;
	CColorStaticST m_totalColor;
	CColorStaticST m_pushColor;
	CColorStaticST m_pullColor;
	CColorStaticST m_seriesColor;	
	CColorStaticST m_findColor;
	CColorStaticST m_manualColor;
	CColorStaticST m_dbColor;
	CColorStaticST m_addColor;
	CHScrollListBox m_listBox;
	myListCtrl m_SignupListCtrl;

	XCATHANDLE catHandle;

	
// Dialog Data
	//{{AFX_DATA(CXPushPage)
	enum { IDD = IDD_XPUSH_PAGE };
	CButton	m_UnRegister;
	CButton	m_Register;
	CButton	m_register;
	CEdit	m_EditTotalNum;
	CEdit	m_EditPullControl;
	CEdit	m_FindNumControl;
	CEdit	m_EditManualControl;
	CEdit	m_EditSeriesControl;
	CEdit	m_EditPushControl;
	CString	m_edit ;
	int	m_edit_push ;
	int	m_edit_series ;
	int	m_edit_pull ;
	int	m_edit_manual ;
	int	m_edit_find ;
	int m_edit_total;
	int		m_CridRadio;
	CString	m_OtherCrid;
	//}}AFX_DATA

// Overrides

	//{{AFX_VIRTUAL(CXPushPage)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CXPushPage)
	afx_msg void OnSignupAdd();
	afx_msg void OnCheckSecondaryProps();
	afx_msg void OnSignupRefresh();
	afx_msg void OnSignupDeleteAll();
	afx_msg void OnSignupDelete();
	afx_msg void OnUpdateProp();
	afx_msg void OnStart();
	afx_msg void clearAddedCrid();
	afx_msg void OnDisplayMode();
	afx_msg void OnSignupRegister();
	afx_msg void OnSignupUnregister();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
	
	ThreadFlag threadFlag;
	XSIGNUP_HANDLE tempSignupHndl;
	CProgressCtrl *Progress;

	void DisplayPrimaryTitles(int i);
	void refresh(CXPushPage* lpParam);
	void fillPrimaryTitles();
	LRESULT updateData(WPARAM,LPARAM);
	void InitSignup ();
	void initGui();
	void initVariables();
	virtual BOOL OnInitDialog();
	void informSignupNum();
	void RefreshNumProp( CListCtrl *pList, XULONG pNum, int curr_line, unsigned long prop );
        void RefreshStringProp( CListCtrl *pList, unsigned char pStr[CRID_BUF_SIZE], int curr_line, int prop );
	void RefreshTimeProp( CListCtrl *pList, XDURATION pTime, int curr_line, int prop );
   
private:
	XSTATUS stat;
	int titles[MAX_TITLES];
	XULONG recNum;
	int readRec;
	bool enable;

};

//{{AFX_INSERT_LOCATION}}


#endif
#endif
