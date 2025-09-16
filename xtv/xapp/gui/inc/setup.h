#if !defined(AFX_STATUS_H__F6800B10_B2E8_4151_8A63_50E9F3FB3239__INCLUDED_)
#define AFX_STATUS_H__F6800B10_B2E8_4151_8A63_50E9F3FB3239__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// setup.h : header file
//
extern "C" {}

/* languages will allways be represented by the 3 chars strings - Isaac Ben Dayan*/
#define LANG_LENGTH 3
/////////////////////////////////////////////////////////////////////////////
// CSetup dialog

class CSetup : public CPropertyPage
{
// Construction
public:
	BOOL OnInitDialog();
	CSetup();   // standard constructor
	~CSetup();

// Dialog Data
	//{{AFX_DATA(CSetup)
	enum { IDD = IDD_SETUP };
	CButton	m_Discard;
	CButton	m_SaveButton;
	CComboBox	m_LedModeCombo;
	CComboBox	m_DelModeCombo;
	BOOL	m_ClosedCaption;
	ULONG	m_DefAverageBitrate;
	BOOL	m_DeletionMode;
	ULONG	m_DiskSizeLimit;
	CString	m_FavoriteAudioLanguage;
	CString	m_FavoriteSubtitlesLanguage;
	ULONG	m_GracePeriod;
	ULONG	m_NumOfLNBs;
	ULONG	m_NumOfTuners;
	BOOL	m_RedundantSubtitle;
	ULONG	m_ReviewBufferDuration;
	ULONG	m_TimeForReminder;
	ULONG	m_AllowedLatency;
	long	m_Tuner1Freq;
	long	m_Tuner2Freq;
	CString	m_Message;
	int		m_AppNotifications;
	long	m_EndRecordGuardTime;
	long	m_StartGuardTime;
	//}}AFX_DATA
protected:


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CSetup)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
	XDATA * m_pAudioLang ;
	XDATA * m_pSubTitleLang ;

	void SaveFields ( void ) ;
	void InitFields ( void ) ;
	void SaveFreq ( int iTuner, ULONG fFreq ) ;

	// Generated message map functions
	//{{AFX_MSG(CSetup)
	afx_msg void OnDiscard();
	afx_msg void OnSave();
	afx_msg void OnChangeAllowedlatency();
	afx_msg void OnClosedcaption();
	afx_msg void OnChangeDefaveragebitrate();
	afx_msg void OnChangeDisksizelimit();
	afx_msg void OnChangeEndrecordguardtime();
	afx_msg void OnChangeFavaulang();
	afx_msg void OnChangeFavsublang();
	afx_msg void OnChangeGraceperiod();
	afx_msg void OnChangeNumberoflnbs();
	afx_msg void OnChangeNumoftuners();
	afx_msg void OnRedundantsubtitle();
	afx_msg void OnChangeRevbufferdur();
	afx_msg void OnChangeStartrecguardtime();
	afx_msg void OnChangeTimebeforereminder();
	afx_msg void OnChangeTuner1freq();
	afx_msg void OnChangeTuner2freq();
	afx_msg void OnEditchangeLedmodecombo();
	afx_msg void OnEditchangeDelmodecombo();
	afx_msg void OnShowWindow(BOOL bShow, UINT nStatus);
	afx_msg void OnSelchangeAppnotifications();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

private:

	BOOL m_bChanged ;
		
	int	m_prev_LedModeCombo ;
	int	m_prev_DelModeCombo ;
	BOOL	m_prev_ClosedCaption ;
	ULONG	m_prev_DefAverageBitrate ;
	BOOL	m_prev_DeletionMode ;
	ULONG	m_prev_DiskSizeLimit ;
	ULONG	m_prev_EndRecordGuardTime ;
	CString	m_prev_FavoriteAudioLanguage ;
	CString	m_prev_FavoriteSubtitlesLanguage ;
	ULONG	m_prev_GracePeriod ;
	ULONG	m_prev_NumOfLNBs ;
	ULONG	m_prev_NumOfTuners ;
	BOOL	m_prev_RedundantSubtitle ;
	ULONG	m_prev_ReviewBufferDuration ;
	ULONG	m_prev_StartGuardTime ;
	ULONG	m_prev_TimeForReminder ;
	ULONG	m_prev_AllowedLatency ;
	long	m_prev_Tuner1Freq ;
	long	m_prev_Tuner2Freq ;
	CString	m_prev_Message ;
	int		m_prev_AppNotifications ;
	const static ULONG Notifications[12] ;
};
//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_STATUS_H__F6800B10_B2E8_4151_8A63_50E9F3FB3239__INCLUDED_)
