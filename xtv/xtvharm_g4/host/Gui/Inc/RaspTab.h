/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
	XtvLite High level Interface

 	Created by Shlomi Rosenberg Jul 2003
  ===========================================================================
  VSS file:    $Workfile: RaspTab.h $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 10:32p $    $Modtime: 7/18/05 11:13a $

\*****************************************************************************/
#if !defined(AFX_RASPTAB_H__8055AC2A_9C3E_4FCB_816F_58DFF65F6F71__INCLUDED_)
#define AFX_RASPTAB_H__8055AC2A_9C3E_4FCB_816F_58DFF65F6F71__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "Harmonizer.h"
#include "ExREditCtrl.h"
#include "XtvLiteH.h"
#include "xtvlite.h"	// Added by ClassView
#include "GeneralTabStreamInfo.h"
#include "KeepPaneInfo.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*typedef struct _RASP_RECORD_OBJECT
{
	XULONG					TunerNumber;
	XULONG					Demux;
	XCONNECTION				XConnection;
	XH_PROGRAM_DESCRIPTOR	pProgramDescription;
	XCHAR					FileName[200];
	RASP_EVENT				pids[XL_MAX_PIDS]; // XL_MAX_PIDS = 32
	XL_STREAM_CONFIG		streamConfig;
} RASP_RECORD_OBJECT;
*/
/* Last packet
*/

#define DSS_LAST_PACKET_ID		0xeee
#define NON_DSS_LAST_PACKET_ID	0x1ffd

/* CRaspTab dialog */
class CRaspTab : public CPropertyPage, public CGeneralTabStreamInfo
{
// Construction
public:
	CRaspTab();
	~CRaspTab();

	DECLARE_DYNCREATE(CRaspTab)

// Implementation
protected:
	bool GetDataByte(long *dataByteInDecimal);
	virtual void UpdateXconnData();
	void UpdateStreamSettings(BOOL dlgShow = FALSE);
	CString GetFileName();
	void AddPID();
	void RemovePID();
	void UpdateAllControls();
	virtual void UpdatePlatform();
	void SaveAllControls();
	void EnableEventsWindow(bool bEnable = true);

	//{{AFX_DATA(CRaspTab)
	enum { IDD = IDD_DIALOG_RASP };
	//CEdit	m_XConnection;
	DWORD       m_edit_corruptionOffset;
	CStatic	m_StaticPayloadLabel;
	CStatic	m_StaticEvLabel;
	CComboBox	m_StreamFileName;
	CEdit m_TargetResultsDir; // Alex: so we can fetch data from GUI
	CButton	m_Btn_XConSettings;
	CButton		m_PrintTicksChkBox;
	CButton		m_chk_btn_xcon_auto_set;
	CListCtrl	m_lbx_tuner_num;
	CButton		m_group_events;
	CListCtrl	m_lbx_PidList;
	CButton		m_btn_browse;
	BOOL		m_chk_pc_comp;
	BOOL		m_chk_save_ticks;
	BOOL		m_chk_debug_print_events;	
	BOOL		m_StopAtLastPacket;
//	BOOL		m_Initialized;
	//}}AFX_DATA

	//{{AFX_VIRTUAL(CRaspTab)
	public:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual BOOL OnInitDialog();
	virtual BOOL PreTranslateMessage(MSG *pMsg);
	virtual BOOL OnSetActive();
	virtual BOOL OnKillActive();
	//}}AFX_VIRTUAL
	
	//{{AFX_MSG(CRaspTab)
	afx_msg void OnBtnSave();
	afx_msg void OnBtnClear();
	afx_msg void OnBtnRecord();
	afx_msg void OnChkPcComp();
	afx_msg void OnChkPrintEvents();
	afx_msg void OnButtonBrowse();
	afx_msg void OnItemchangedListPid(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnKeydownListPid(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnBtnOpen();
	afx_msg void OnBtnAddpid();
	afx_msg void OnBtnRempid();
	afx_msg void OnBtnRecAll();
	afx_msg void OnBtnStop();
	afx_msg void OnDropdownRaspFileName();
	afx_msg void OnBtnXconsettings();
	afx_msg void OnKillfocusRaspFileName();
	afx_msg void OnChangeXconnection();
//	afx_msg void OnEditchangeXconnection();
	afx_msg void OnSelchangeXconnection();
	afx_msg void OnSetfocusXconnection();
	//}}AFX_MSG

private:
	CFont				m_Font;
	CButton				m_Eevents	[NUM_EVENTS];
	CButton				m_Payloads	[NUM_EVENTS];
	int					m_XConIdx;
	CExREditCtrl		m_PidToAdd;
	CExREditCtrl		m_CorruptionDataByte;
	CString				m_WritingFilesPath;
	CString				m_WrintingFilesBaseName;
	static unsigned long m_LastPacketID;

	// Keep all masks per PID for the current xConn
	XULONG				m_EventMask   [PIDS_MAX];
	XULONG				m_PayloadsMask[PIDS_MAX];
	XULONG				m_PidList	  [PIDS_MAX];

	// Service Functions
	void	SetEventMaskToGUI(XULONG bitMask);
	XULONG	GetEventMaskFromGUI();
	void	SetPayloadMaskToGUI(XULONG bitMask);
	XULONG	GetPayloadMaskFromGUI();

	// Main record function
	void RaspRecord(int xConn,XUCHAR is_Run_Rasp); 


	DECLARE_MESSAGE_MAP()
};


//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.
#endif // !defined(AFX_RASPTAB_H__8055AC2A_9C3E_4FCB_816F_58DFF65F6F71__INCLUDED_)
