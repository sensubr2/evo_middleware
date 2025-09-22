#if !defined(AFX_PLAYTAB_H__745C6EF2_F0CB_4926_96A1_3C8AEC9B9AC6__INCLUDED_)
#define AFX_PLAYTAB_H__745C6EF2_F0CB_4926_96A1_3C8AEC9B9AC6__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// PlayTab.h : header file
//
#include "Harmonizer.h"
#include "ExREditCtrl.h"
#include "GeneralTabStreamInfo.h"
/////////////////////////////////////////////////////////////////////////////
// CPlayTab dialog

#define NUM_PLAY_DEMUXES_SUPPORTED	NUM_OF_DEMUXES
#define NUM_PLAY_DECODERS_SUPPORTED	NUM_OF_DECODERS
#define NUM_PLAY_TUNERS_SUPPORTED	NUM_OF_TUNERS

class CPlayTab : public CPropertyPage, public CGeneralTabStreamInfo
{
	DECLARE_DYNCREATE(CPlayTab)

private:
	static XULONG ctol(XUCHAR *arg, int length);
// Construction
public:
	BOOL m_automatic_getpos_flag;
	CButton m_auto_get_position_chk_box_ctrl;
	long m_edit_returned_display_position;
	CPlayTab();
	~CPlayTab();
	static DWORD WINAPI ThreadGetPositionFunc(PVOID p);
	static DWORD WINAPI ThreadFbFSticky(PVOID p);
// Dialog Data
	//{{AFX_DATA(CPlayTab)
	enum { IDD = IDD_DIALOG_PLAY };
	CButton	m_btn_pause;
	CComboBox	m_FileNameCombo;
	CButton	m_Btn_XConSettings;
	CComboBox	m_DecoderToUse;
	CButton	m_btn_stop;
	CButton	m_btn_forward;
	CButton	m_btn_backward;
	CButton	m_btn_play;
	DWORD	m_edit_speed;
	int		m_radio_seek_mode;
	int		m_radio_scrambled;
	CString	m_StaticInfo;
	int		m_radio_emm_enabled;
	long	m_emm_xconnection;
	int		m_radio_live;
	int		m_radio_live_tmp;
	long	m_edit_position;
	DWORD	m_edit_elapse_btw_get_pos;
	BOOL    m_btn_checkbox_flag;
	CComboBox	m_DynaModeCombo;
	BOOL	m_fbf;
	BOOL	m_sticky;
	int		m_sticky_direction;
	//}}AFX_DATA

	void PlayInfFromFile(char *Path);
	void PlayInfToFile(char *Path);
	void PlayInfClear();

	CExREditCtrl	m_VideoPlayPid;
	CExREditCtrl	m_VideoEcmPid;
	CExREditCtrl	m_AudioPlayPid;
	CExREditCtrl	m_AudioEcmPid;
	CExREditCtrl	m_PcrPid;
    CExREditCtrl    m_EmmPid;
// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CPlayTab)
	virtual BOOL OnSetActive();
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	void Pause();
	virtual void UpdateXconnData();
	void UpdatePlatform();
   /*   int GetTuner();    */
	void SaveAllControls();
	void UpdateAllControls();
	CString GetFileName();
	void DisableAutoGetPositionSection();
	void EnableAutoGetPositionSection();		
	// Generated message map functions
	//{{AFX_MSG(CPlayTab)
	virtual BOOL OnInitDialog();
	afx_msg void OnBtnBackward();
	afx_msg void OnBtnClear();
	afx_msg void OnBtnForward();
	afx_msg void OnBtnOpen();
	afx_msg void OnBtnSave();
	afx_msg void OnBtnSeek();
	afx_msg void OnButtonPlay();
	afx_msg void OnButtonStop();
	afx_msg void OnButtonPause();
	afx_msg void OnRadioClear();
	afx_msg void OnRadioScrambled();
	afx_msg void OnRadioLive();
	afx_msg void OnRadioHdd();
	afx_msg void OnRadioEmmDisabled();
	afx_msg void OnRadioEmmEnabled();
	afx_msg void OnDropdownFileNameCombo();
	afx_msg void OnKillfocusFileNameCombo();
	afx_msg void OnEditchangeComboPlayDecoder();
	afx_msg void OnSetfocusFileNameCombo();
	afx_msg void OnEditchangeFileNameCombo();
	afx_msg void OnBtnXconsettings();
	afx_msg void OnEditchangeComboPlayTuner();
	afx_msg void OnKillfocusComboPlayTuner();
	afx_msg void OnSelchangeComboPlayTuner();
	afx_msg void OnSetfocusComboPlayTuner();
	afx_msg void OnSelchangeXconnection();
	afx_msg void OnSetfocusXconnection();
	afx_msg void OnStatEcmsGroup();
	afx_msg void OnChangeEditPosition();
	afx_msg void OnButtonGetPosition();
	afx_msg void OnAutoGetPosition();
	afx_msg void OnRadioRb();
	afx_msg void OnSelchangeComboxad();
	afx_msg void OnFbf();
	afx_msg void OnSticky();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_PLAYTAB_H__745C6EF2_F0CB_4926_96A1_3C8AEC9B9AC6__INCLUDED_)
