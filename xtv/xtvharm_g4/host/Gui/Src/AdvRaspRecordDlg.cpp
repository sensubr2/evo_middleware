// AdvRaspRecordDlg.cpp : implementation file
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "AdvRaspRecordDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CAdvRaspRecordDlg dialog


CAdvRaspRecordDlg::CAdvRaspRecordDlg(raspRecordInf *parent_raspRecordInf,CWnd* pParent /*=NULL*/)
	: CDialog(CAdvRaspRecordDlg::IDD, pParent)
{
	p_raspRecordInf=parent_raspRecordInf;

	
	//{{AFX_DATA_INIT(CAdvRaspRecordDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CAdvRaspRecordDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAdvRaspRecordDlg)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CAdvRaspRecordDlg, CDialog)
	//{{AFX_MSG_MAP(CAdvRaspRecordDlg)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CAdvRaspRecordDlg::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	// TODO: Add extra initialization here
	m_redit_ecma.SubclassDlgItem(IDC_RICHEDIT_ECMA,this);
	m_redit_ecma.SetEventMask(ENM_CHANGE);
	m_redit_ecmv.SubclassDlgItem(IDC_RICHEDIT_ECMV,this);
	m_redit_ecmv.SetEventMask(ENM_CHANGE);
	m_redit_esna.SubclassDlgItem(IDC_RICHEDIT_ESNA,this);
	m_redit_esna.SetEventMask(ENM_CHANGE);
	m_redit_esnv.SubclassDlgItem(IDC_RICHEDIT_ESNV,this);
	m_redit_esnv.SetEventMask(ENM_CHANGE);
	m_redit_esta.SubclassDlgItem(IDC_RICHEDIT_ESTA,this);
	m_redit_esta.SetEventMask(ENM_CHANGE);
	m_redit_estv.SubclassDlgItem(IDC_RICHEDIT_ESTV,this);
	m_redit_estv.SetEventMask(ENM_CHANGE);
	m_redit_nida.SubclassDlgItem(IDC_RICHEDIT_NIDA,this);
	m_redit_nida.SetEventMask(ENM_CHANGE);
	m_redit_nidv.SubclassDlgItem(IDC_RICHEDIT_NIDV,this);
	m_redit_nidv.SetEventMask(ENM_CHANGE);
	m_redit_sida.SubclassDlgItem(IDC_RICHEDIT_SIDA,this);
	m_redit_sida.SetEventMask(ENM_CHANGE);
	m_redit_sidv.SubclassDlgItem(IDC_RICHEDIT_SIDV,this);
	m_redit_sidv.SetEventMask(ENM_CHANGE);
	m_redit_tida.SubclassDlgItem(IDC_RICHEDIT_TIDA,this);
	m_redit_tida.SetEventMask(ENM_CHANGE);
	m_redit_tidv.SubclassDlgItem(IDC_RICHEDIT_TIDV,this);
	m_redit_tidv.SetEventMask(ENM_CHANGE);

	m_redit_ecma.SetTextFromLong(p_raspRecordInf->pProgramDescription.AudioStreamDescription.ecm_pid);
	m_redit_ecmv.SetTextFromLong(p_raspRecordInf->pProgramDescription.VideoStreamDescription.ecm_pid);
	m_redit_esna.SetTextFromLong(p_raspRecordInf->pProgramDescription.AudioStreamDescription.es_number);
	m_redit_esnv.SetTextFromLong(p_raspRecordInf->pProgramDescription.VideoStreamDescription.es_number);
	m_redit_esta.SetTextFromLong(p_raspRecordInf->pProgramDescription.AudioStreamDescription.es_type);
	m_redit_estv.SetTextFromLong(p_raspRecordInf->pProgramDescription.VideoStreamDescription.es_type);
	m_redit_nida.SetTextFromLong(p_raspRecordInf->pProgramDescription.AudioStreamDescription.network_id);
	m_redit_nidv.SetTextFromLong(p_raspRecordInf->pProgramDescription.VideoStreamDescription.network_id);
	m_redit_sida.SetTextFromLong(p_raspRecordInf->pProgramDescription.AudioStreamDescription.service_id);
	m_redit_sidv.SetTextFromLong(p_raspRecordInf->pProgramDescription.VideoStreamDescription.service_id);
	m_redit_tida.SetTextFromLong(p_raspRecordInf->pProgramDescription.AudioStreamDescription.transponder_id);
	m_redit_tidv.SetTextFromLong(p_raspRecordInf->pProgramDescription.VideoStreamDescription.transponder_id);

	char tStr[200];
	sprintf(tStr,"Advanced Settings for tuner number - %d",p_raspRecordInf->TunerNumber);
	GetDlgItem(IDC_STAT_ADV_SET)->SetWindowText(tStr);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

/////////////////////////////////////////////////////////////////////////////
// CAdvRaspRecordDlg message handlers

void CAdvRaspRecordDlg::OnOK() 
{
	// TODO: Add extra validation here
	p_raspRecordInf->pProgramDescription.AudioStreamDescription.ecm_pid=m_redit_ecma.GetTextToLong();
	p_raspRecordInf->pProgramDescription.VideoStreamDescription.ecm_pid=m_redit_ecmv.GetTextToLong();
	p_raspRecordInf->pProgramDescription.AudioStreamDescription.es_number=m_redit_esna.GetTextToLong();
	p_raspRecordInf->pProgramDescription.VideoStreamDescription.es_number=m_redit_esnv.GetTextToLong();
	p_raspRecordInf->pProgramDescription.AudioStreamDescription.es_type=m_redit_esta.GetTextToLong();
	p_raspRecordInf->pProgramDescription.VideoStreamDescription.es_type=m_redit_estv.GetTextToLong();
	p_raspRecordInf->pProgramDescription.AudioStreamDescription.network_id=m_redit_nida.GetTextToLong();
	p_raspRecordInf->pProgramDescription.VideoStreamDescription.network_id=m_redit_nidv.GetTextToLong();
	p_raspRecordInf->pProgramDescription.AudioStreamDescription.service_id=m_redit_sida.GetTextToLong();
	p_raspRecordInf->pProgramDescription.VideoStreamDescription.service_id=m_redit_sidv.GetTextToLong();
	p_raspRecordInf->pProgramDescription.AudioStreamDescription.transponder_id=m_redit_tida.GetTextToLong();
	p_raspRecordInf->pProgramDescription.VideoStreamDescription.transponder_id=m_redit_tidv.GetTextToLong();
	
	CDialog::OnOK();
}

