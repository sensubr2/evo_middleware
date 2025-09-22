// PortDialog.cpp : implementation file
//

#include "stdafx.h"
#include "Harmonizer.h"
#include "PortDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CPortDialog dialog


CPortDialog::CPortDialog(CWnd* pParent /*=NULL*/)
	: CDialog(CPortDialog::IDD, pParent)
{
	//{{AFX_DATA_INIT(CPortDialog)
	//}}AFX_DATA_INIT
	
}


void CPortDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPortDialog)
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CPortDialog, CDialog)
	//{{AFX_MSG_MAP(CPortDialog)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CPortDialog message handlers
/*
BOOL CPortDialog::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	HANDLE hCom;
	char comStr[5];
	for(int i=1;i<5;i++)
	{
		sprintf(comStr,"com%d",i);
		hCom = CreateFile( comStr,
                     GENERIC_READ | GENERIC_WRITE,
                     0,				
                     NULL,			
                     OPEN_EXISTING, 
                     0,				
                     NULL			
                     );

		if (hCom != INVALID_HANDLE_VALUE)
		{
			m_cmb_port.AddString(comStr);
			CloseHandle(hCom);
		}
	}
	m_cmb_port.SetCurSel(0);
	return TRUE;  
}
*/
//int CPortDialog::GetSelectedPort(){return port;}
/*
void CPortDialog::OnOK() 
{
	char sPort[6];
	m_cmb_port.GetLBText(m_cmb_port.GetCurSel(),sPort);
	port=sPort[3]-'0';
	CDialog::OnOK();
}
*/
