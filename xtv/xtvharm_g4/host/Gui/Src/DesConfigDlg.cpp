// DesConfigDlg.cpp : implementation file
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "HarmonizerDlg.h"
#include "DesConfigDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//static char des_file_path[200]="des_keys.des";

/////////////////////////////////////////////////////////////////////////////
// CDesConfigDlg dialog


CDesConfigDlg::CDesConfigDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CDesConfigDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDesConfigDlg)
	//}}AFX_DATA_INIT
	parent_des_inf=NULL;
}


void CDesConfigDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDesConfigDlg)
	DDX_Control(pDX, ID_BUTTON_INIT_DES, m_button_init_des);
	DDX_Control(pDX, IDC_STAT_DES_INIT_GRP, m_stat_des_init_grp);
	DDX_Control(pDX, IDC_STAT_DES_INIT, m_stat_des_init);
	DDX_Control(pDX, IDC_EDIT_DES_BLK_SIZE, m_edit_des_blk_size);
	DDX_Control(pDX, IDOK, m_btn_activate);
	DDX_Control(pDX, IDC_CMB_DES_WRITE_KEY, m_cmb_write_key);
	DDX_Control(pDX, IDC_CMB_DES_READ_KEY, m_cmb_read_key);
	DDX_Control(pDX, IDC_CMB_DES_BASE_KEY, m_cmb_base_key);
	//}}AFX_DATA_MAP
}

void CDesConfigDlg::SetParentDesInfPtr(desInf *_parent_des_inf)
{
	parent_des_inf = _parent_des_inf;
}

int CDesConfigDlg::IsBaseKeyExist(char *_baseKey)
{
	char tmpKey[100];
	CString tmpStr;
	int in;

	sprintf(tmpKey,"%.2x %.2x %.2x %.2x\0",(unsigned char)_baseKey[0],(unsigned char)_baseKey[1],(unsigned char)_baseKey[2],(unsigned char)_baseKey[3]);
	in=m_cmb_base_key.GetCount();
	while(in>0)
	{
		in--;
		m_cmb_base_key.GetLBText(in,tmpStr);
		if((tmpStr==tmpKey)==TRUE)
			return in;
	}
	return -1;
}

int CDesConfigDlg::IsRWKeyExist(char *_rwKey)
{
	char tmpKey[100];
	CString tmpStr;
	int in;

	sprintf(tmpKey,"%.2x %.2x %.2x %.2x %.2x %.2x %.2x %.2x\0",(unsigned char)_rwKey[0],(unsigned char)_rwKey[1],(unsigned char)_rwKey[2],(unsigned char)_rwKey[3],(unsigned char)_rwKey[4],(unsigned char)_rwKey[5],(unsigned char)_rwKey[6],(unsigned char)_rwKey[7]);
	in=m_cmb_read_key.GetCount();
	while(in>0)
	{
		in--;
		m_cmb_read_key.GetLBText(in,tmpStr);
		if((tmpStr==tmpKey)==TRUE)
			return in;
	}
	return -1;
}

void CDesConfigDlg::AddBaseKey(char *_baseKey)
{
	CString tmpKeyStr;
	tmpKeyStr.Format("%.2x %.2x %.2x %.2x\0",(unsigned char)_baseKey[0],(unsigned char)_baseKey[1],(unsigned char)_baseKey[2],(unsigned char)_baseKey[3]);
	m_cmb_base_key.AddString(tmpKeyStr);
}

void CDesConfigDlg::AddRWKey(char *_rwKey)
{
	CString tmpKeyStr;
	tmpKeyStr.Format("%.2x %.2x %.2x %.2x %.2x %.2x %.2x %.2x\0",(unsigned char)_rwKey[0],(unsigned char)_rwKey[1],(unsigned char)_rwKey[2],(unsigned char)_rwKey[3],(unsigned char)_rwKey[4],(unsigned char)_rwKey[5],(unsigned char)_rwKey[6],(unsigned char)_rwKey[7]);
	m_cmb_read_key.AddString(tmpKeyStr);
	m_cmb_write_key.AddString(tmpKeyStr);
}

BOOL CDesConfigDlg::SetKeyAsStr(char *inKey,char *outStr,int key_size)
{
	switch(key_size)
	{
	case 4:
		sprintf(outStr,"%.2x %.2x %.2x %.2x\0",(unsigned char)inKey[0],(unsigned char)inKey[1],(unsigned char)inKey[2],(unsigned char)inKey[3]);
		break;
	case 8:
		sprintf(outStr,"%.2x %.2x %.2x %.2x %.2x %.2x %.2x %.2x\0",(unsigned char)inKey[0],(unsigned char)inKey[1],(unsigned char)inKey[2],(unsigned char)inKey[3],(unsigned char)inKey[4],(unsigned char)inKey[5],(unsigned char)inKey[6],(unsigned char)inKey[7]);
		break;
	}
	return TRUE;
}

BOOL CDesConfigDlg::GetKeyFromStr(char *outKey,char *inStr,int key_size)
{
	for(int i=0;i<key_size;i++)
		sscanf(&inStr[i*3],"%x",(unsigned char*)&outKey[i]);
	return TRUE;
}

BOOL CDesConfigDlg::UpdateRWCmb(char *_baseKey)
{
	int tmp_key_index;
	desInf tmp_des_inf;
	DWORD fileIndex=0,fileSize;
	fileSize=NUM_OF_TABLE_KEYS*SECONDARY_KEY_SIZE;
	m_cmb_read_key.ResetContent();
	m_cmb_write_key.ResetContent();
	while(fileIndex<fileSize)
	{
		memcpy(&tmp_des_inf.baseKey,&SecondaryKeyTable[fileIndex/SECONDARY_KEY_SIZE][0],sizeof(tmp_des_inf.baseKey));
		memcpy(&tmp_des_inf.lastReadKey,&SecondaryKeyTable[fileIndex/SECONDARY_KEY_SIZE][4],sizeof(tmp_des_inf.lastReadKey));
		if(!memcmp(_baseKey,tmp_des_inf.baseKey,4))
			if(IsRWKeyExist(tmp_des_inf.lastReadKey)==-1)
				AddRWKey(tmp_des_inf.lastReadKey);
		fileIndex+=SECONDARY_KEY_SIZE;
	}
	tmp_key_index=IsRWKeyExist(parent_des_inf->lastReadKey);
	if(tmp_key_index>=0)
		m_cmb_read_key.SetCurSel(tmp_key_index);
	else
		m_cmb_read_key.SetCurSel(0);
	
	tmp_key_index=IsRWKeyExist(parent_des_inf->lastWriteKey);
	if(tmp_key_index>=0)
		m_cmb_write_key.SetCurSel(tmp_key_index);
	else
		m_cmb_write_key.SetCurSel(0);
	return TRUE;
}

BEGIN_MESSAGE_MAP(CDesConfigDlg, CDialog)
	//{{AFX_MSG_MAP(CDesConfigDlg)
	ON_CBN_SELCHANGE(IDC_CMB_DES_BASE_KEY, OnSelchangeCmbDesBaseKey)
	ON_BN_CLICKED(ID_BUTTON_INIT_DES, OnButtonInitDes)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDesConfigDlg message handlers

BOOL CDesConfigDlg::OnInitDialog() 
{
	CDialog::OnInitDialog();
	desInf tmp_des_inf;
	CString		sDesEncryptionBlockSize;
	
	if(parent_des_inf == NULL)
		return FALSE;

	DWORD fileIndex=0,fileSize,previous_index=0,tmp_in;
	
	fileSize=NUM_OF_TABLE_KEYS*SECONDARY_KEY_SIZE;
		
	m_cmb_base_key.EnableWindow();
	while(fileIndex<fileSize)
	{
		memcpy(&tmp_des_inf.baseKey,&SecondaryKeyTable[fileIndex/SECONDARY_KEY_SIZE][0],sizeof(tmp_des_inf.baseKey));
		fileIndex+=SECONDARY_KEY_SIZE;
		if(IsBaseKeyExist(tmp_des_inf.baseKey) == -1)
			AddBaseKey(tmp_des_inf.baseKey);
		tmp_in=IsBaseKeyExist(parent_des_inf->baseKey);
		if(tmp_in != -1)
			previous_index=tmp_in; /*(fileIndex/SECONDARY_KEY_SIZE)-1;*/
	}
	m_cmb_base_key.SetCurSel(previous_index);

	CString tmpStr;
	m_cmb_base_key.GetLBText(previous_index,tmpStr);
	GetKeyFromStr(tmp_des_inf.baseKey,tmpStr.GetBuffer(100),4);
	UpdateRWCmb(tmp_des_inf.baseKey);
	if(parent_des_inf->isDesInit & DES_NOT_INITIALIZED)
	{
		if(parent_des_inf->isDesInit & DES_WRONG_INITIALIZATION)//back from trying initialize the des.
		{
			theApp.DoMessageBox("Des initialization failed!", MB_ICONHAND | MB_OK, 0);
			parent_des_inf->isDesInit = DES_NOT_INITIALIZED;
			m_edit_des_blk_size.SetWindowText(parent_des_inf->c_des_encryption_block_size);
		}
		else //first time getting into des configuration dialog.
		{
			CHarmRegistry::GetValue(CHarmRegistry::HARM_KEY_DES_ENCRYPTION_BLOCK_SIZE,sDesEncryptionBlockSize);
			m_edit_des_blk_size.SetWindowText(sDesEncryptionBlockSize);
		}
	}
	else
		m_button_init_des.EnableWindow(FALSE);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDesConfigDlg::OnSelchangeCmbDesBaseKey() 
{
	char cur_base_key[10];
	CString tmpStr;
	int cur_sel=m_cmb_base_key.GetCurSel();
	m_cmb_base_key.GetLBText(cur_sel,tmpStr);
	GetKeyFromStr(cur_base_key,tmpStr.GetBuffer(100),4);
	UpdateRWCmb(cur_base_key);
}

void CDesConfigDlg::OnCancel() 
{
	CDialog::OnCancel();
}

void CDesConfigDlg::OnOK() 
{
	CString tmpStr;
	if(parent_des_inf->isDesInit & DES_NOT_INITIALIZED)
	{
		theApp.DoMessageBox("Please initialize the des pc simulator first!",MB_ICONEXCLAMATION | MB_OK,0);
		return;
	}
	int cur_sel=m_cmb_base_key.GetCurSel();
	m_cmb_base_key.GetLBText(cur_sel,tmpStr);
	GetKeyFromStr(parent_des_inf->baseKey,tmpStr.GetBuffer(100),4);
	cur_sel=m_cmb_read_key.GetCurSel();
	m_cmb_read_key.GetLBText(cur_sel,tmpStr);
	GetKeyFromStr(parent_des_inf->lastReadKey,tmpStr.GetBuffer(100),8);
	cur_sel=m_cmb_write_key.GetCurSel();
	m_cmb_write_key.GetLBText(cur_sel,tmpStr);
	GetKeyFromStr(parent_des_inf->lastWriteKey,tmpStr.GetBuffer(100),8);

	CDialog::OnOK();
}

void CDesConfigDlg::OnButtonInitDes() 
{
	m_edit_des_blk_size.GetLine(0,parent_des_inf->c_des_encryption_block_size);
	CDialog::OnOK();
}

void CDesConfigDlg::Silent()
{
	if (this->Create(IDD_DLG_DES_CONF))
		OnButtonInitDes();
}