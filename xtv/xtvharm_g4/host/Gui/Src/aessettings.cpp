// aexsettings.cpp : implementation file
//

#include "stdafx.h"
#include "harmonizer.h"
#include "Harm_Des_Defines.h"
#include "aessettings.h"
#include "xconsettings.h"
#include "engine.h"
#include <ctype.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


#define DES_MAX_BASE_KEY_LENGTH   8
#define	DES_MAX_READ_KEY_LENGTH   16
#define	DES_MAX_WRITE_KEY_LENGTH  16

#define ECB_MAX_BASE_KEY_LENGTH   16
#define	ECB_MAX_READ_KEY_LENGTH   16
#define	ECB_MAX_WRITE_KEY_LENGTH  16
/////////////////////////////////////////////////////////////////////////////
// CAESSettings dialog


CAESSettings::supported_algo CAESSettings::m_Algos[AES_ALGO_LAST] = {
	{AES_ALGO_DES,"DES"},
	{AES_ALGO_ECB,"ECB"}
};



/*===========================================================================*/
CAESSettings::CAESSettings(XCONNECTION xCon, CWnd* pParent /*=NULL*/)
	: CDialog(CAESSettings::IDD, pParent)
{
	//{{AFX_DATA_INIT(CAESSettings)
	m_bSSEnable = TRUE;
	//}}AFX_DATA_INIT
	m_Xconnection.Format("%d",xCon);

	// initialize all members to Zero
	m_SelectedAlgo = AES_ALGO_DES;
	isEnable       = FALSE;

	memset(m_BaseKeyBuffer,0,MAX_KEY_LENGTH );
	memset(m_ReadKeyBuffer,0,MAX_KEY_LENGTH );
	memset(m_WriteKeyBuffer,0,MAX_KEY_LENGTH);

	PrevSel = -1;	// no algorithm is selected
}


/*===========================================================================*/
void CAESSettings::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAESSettings)
	DDX_Control(pDX, IDC_BASE_KEY,   m_BaseKey);
	DDX_Control(pDX, IDC_READ_KEY,   m_ReadKey);
	DDX_Control(pDX, IDC_WRITE_KEY, m_WriteKey);
	DDX_Control(pDX, IDC_SS_ALGORITHM, m_AlgoCombo);
	DDX_Check(pDX, IDC_CHECK_ENABLE_SS, m_bSSEnable);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CAESSettings, CDialog)
	//{{AFX_MSG_MAP(CAESSettings)
	ON_CBN_SELCHANGE(IDC_AES_ALGORITHM, OnSelchangeSSAlgorithm)
	ON_BN_CLICKED(IDC_CHECK_ENABLE_SS, OnCheckEnableSs)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CAESSettings message handlers

/*===========================================================================*/
BOOL CAESSettings::OnInitDialog()
{
	CRect rcSize;
	if (CDialog::OnInitDialog())
	{
		// Set Title Text
		SetWindowText("Secondary Scrambling - xConnection (" + m_Xconnection + ")");


		// Set registry keys
		m_BaseKey.SetRegistryKey(CHarmRegistry::HARM_KEY_SS_BASE_KEY);
		m_ReadKey.SetRegistryKey(CHarmRegistry::HARM_KEY_SS_READ_KEY);
		m_WriteKey.SetRegistryKey(CHarmRegistry::HARM_KEY_SS_WRITE_KEY);


		/* fill the algorithms combo */
		for (int i=0; i < (int)AES_ALGO_LAST; i++)
		{
			m_AlgoCombo.AddString(m_Algos[i].Algo_name);
		}

		// set the "selected" Algorithem
		m_AlgoCombo.SetCurSel(m_SelectedAlgo);
		OnSelchangeSSAlgorithm();


		// Enable/Disable SS
		m_bSSEnable = isEnable;
		UpdateData(false);
		OnCheckEnableSs();


		// Set Keys text
		m_BaseKey.SetBuffer(m_BaseKeyBuffer,m_BaseKey.GetTextLimit()/2);
		m_ReadKey.SetBuffer(m_ReadKeyBuffer,m_ReadKey.GetTextLimit()/2);
		m_WriteKey.SetBuffer(m_WriteKeyBuffer,m_WriteKey.GetTextLimit()/2);
		
		return TRUE;
	}
	else
		return FALSE;
}

/*===========================================================================*/
void CAESSettings::OnCancel() 
{
	// TODO: Add extra cleanup here
	
	char key[10];
	m_ReadKey.GetBuffer(m_ReadKeyBuffer,MAX_KEY_LENGTH);
	GetReadKey(key,20);
	
	CDialog::OnCancel();
}

/*===========================================================================*/
void CAESSettings::OnOK() 
{
	// TODO: Add extra validation here

	// update all parametrs from window into the members
	m_BaseKey.GetBuffer(m_BaseKeyBuffer,MAX_KEY_LENGTH);
	m_ReadKey.GetBuffer(m_ReadKeyBuffer,MAX_KEY_LENGTH);
	m_WriteKey.GetBuffer(m_WriteKeyBuffer,MAX_KEY_LENGTH);

	m_SelectedAlgo = m_Algos[m_AlgoCombo.GetCurSel()].Algo_id;

	isEnable = m_bSSEnable;

	CDialog::OnOK();
				return;
			}

/*===========================================================================*/
void CAESSettings::OnSelchangeSSAlgorithm() 
			{
	// TODO: Add your control notification handler code here
	int CurSel;
	CStatic *pStatic = NULL;

	CurSel = m_AlgoCombo.GetCurSel();

	
	// if no change - return (do nothing)
	if (PrevSel == CurSel)
		return;
	
	// update the selected index
	PrevSel = CurSel;

	// Clear all text
	m_BaseKey.SetWindowText("");
	m_ReadKey.SetWindowText("");
	m_WriteKey.SetWindowText("");

	switch (m_Algos[CurSel].Algo_id)
{
	case AES_ALGO_DES:

		// Set Max text limits
		m_BaseKey.LimitText(DES_MAX_BASE_KEY_LENGTH);
		m_ReadKey.LimitText(DES_MAX_READ_KEY_LENGTH);
		m_WriteKey.LimitText(DES_MAX_WRITE_KEY_LENGTH);

		// Show the Write Key
		m_WriteKey.ShowWindow(SW_SHOW);
		pStatic = (CStatic*)GetDlgItem(IDC_STATIC_READ_KEY);
		pStatic->ShowWindow(SW_SHOW);

		break;
	case AES_ALGO_ECB:

		// Set Max text limits
		m_BaseKey.LimitText(ECB_MAX_BASE_KEY_LENGTH);
		m_ReadKey.LimitText(ECB_MAX_READ_KEY_LENGTH);
		m_WriteKey.LimitText(ECB_MAX_WRITE_KEY_LENGTH);

		// Hide the Write Key
		m_WriteKey.ShowWindow(SW_HIDE);
		pStatic = (CStatic*)GetDlgItem(IDC_STATIC_READ_KEY);
		pStatic->ShowWindow(SW_HIDE);
		break;
	default:
		break;

	}	

}



// Enable or disable Secondary Srcamblig
void CAESSettings::OnCheckEnableSs() 
{
	// TODO: Add your control notification handler code here

	UpdateData();

	if (m_bSSEnable)
	{
		m_AlgoCombo.EnableWindow(TRUE);
		m_BaseKey.EnableWindow  (TRUE);
		m_ReadKey.EnableWindow  (TRUE);
		m_WriteKey.EnableWindow (TRUE);
		}
		else
		{
		m_AlgoCombo.EnableWindow(FALSE);
		m_BaseKey.EnableWindow  (FALSE);
		m_ReadKey.EnableWindow  (FALSE);
		m_WriteKey.EnableWindow (FALSE);
		}
	}
		


int CAESSettings::GetReadKey(char* key, int MaxLength)
{
	int keyLength = 0;

	// the KeyLength is the smallest value between MaxLength and MAX_KEY_LENGTH
	keyLength = (MaxLength<MAX_KEY_LENGTH?MaxLength:MAX_KEY_LENGTH);

	// Copy the result
	memcpy(key,m_ReadKeyBuffer,keyLength);

	return keyLength;
}
int CAESSettings::GetWriteKey(char* key, int MaxLength)
{
	int keyLength = 0;
	
	// the KeyLength is the smallest value between MaxLength and MAX_KEY_LENGTH
	keyLength = (MaxLength<MAX_KEY_LENGTH?MaxLength:MAX_KEY_LENGTH);

	// Copy the result
	memcpy(key,m_WriteKeyBuffer,keyLength);

	return keyLength;
	}

int  CAESSettings::GetBaseKey(char* key, int MaxLength)
	{
	int keyLength = 0;

	// the KeyLength is the smallest value between MaxLength and MAX_KEY_LENGTH
	keyLength = (MaxLength<MAX_KEY_LENGTH?MaxLength:MAX_KEY_LENGTH);

	// Copy the result
	memcpy(key,m_BaseKeyBuffer,keyLength);

	return keyLength;
}

// Set Keys methods
int CAESSettings::SetReadKey(char* key, int length)
{
	int keyLength = 0;
		
	// the KeyLength is the smallest value between length and MAX_KEY_LENGTH
	keyLength = (length<MAX_KEY_LENGTH?length:MAX_KEY_LENGTH);

	// Copy the result
	memcpy(m_ReadKeyBuffer,key,keyLength);

	return keyLength;
		}

int CAESSettings::SetWriteKey(char* key, int length)
		{
		int keyLength = 0;

	// the KeyLength is the smallest value between length and MAX_KEY_LENGTH
	keyLength = (length<MAX_KEY_LENGTH?length:MAX_KEY_LENGTH);

	// Copy the result
	memcpy(m_WriteKeyBuffer,key,keyLength);

	return keyLength;
}

int CAESSettings::SetBaseKey(char* key, int length)
{
		int keyLength = 0;
		
	// the KeyLength is the smallest value between length and MAX_KEY_LENGTH
	keyLength = (length<MAX_KEY_LENGTH?length:MAX_KEY_LENGTH);

	// Copy the result
	memcpy(m_BaseKeyBuffer,key,keyLength);

	return keyLength;
		}

// Get/Set Secondary Scramblig type
void CAESSettings::SetSSType(AES_TYPES type)
			{
	m_SelectedAlgo = type;
				return;
			}

CAESSettings::AES_TYPES CAESSettings::GetSSType()
		{
	return m_SelectedAlgo;
	}


// Enable Secondary Scramblig
void CAESSettings::EnableSS(BOOL enable)
	{
	isEnable = enable;
	return;
}


BOOL CAESSettings::IsEnable()
	{
	return isEnable;
}

