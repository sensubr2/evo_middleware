// Notify.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "notify.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


CNotify *notify;

/////////////////////////////////////////////////////////////////////////////
// CNotify property page

IMPLEMENT_DYNCREATE(CNotify, CPropertyPage)

/*---------------------------------------------------------------------------*/
CNotify::CNotify() : CPropertyPage(CNotify::IDD)
{
	//{{AFX_DATA_INIT(CNotify)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}

/*---------------------------------------------------------------------------*/
CNotify::~CNotify()
{
	for(int i = 0; i< NUM_DESTINATIONS; i++)
	{
		m_Notifications[i].clear();
	}
}

/*---------------------------------------------------------------------------*/
void CNotify::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CNotify)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}

/*---------------------------------------------------------------------------*/
BEGIN_MESSAGE_MAP(CNotify, CPropertyPage)
	//{{AFX_MSG_MAP(CNotify)
	ON_WM_SHOWWINDOW()
	ON_BN_CLICKED(IDC_SAVE, OnSave)
	ON_BN_CLICKED(IDC_CLEAR, OnClear)
	ON_BN_CLICKED(IDC_REFRESH, OnRefresh)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CNotify message handlers

/*---------------------------------------------------------------------------*/
BOOL CNotify::OnInitDialog()
{
 	if (CDialog::OnInitDialog())
	{
		int i = 0;
		//for (int i = 0; i < NUM_DESTINATIONS; i++)
			m_NotifyRep[i].Create(WS_CHILD|WS_VISIBLE|WS_BORDER|LVS_REPORT,
								  CRect(10,50,550,550), this, 1);
								  //CRect(10,50+i*300,550,200+300*i), this, 1);
		
			m_NotifyText[i] = "";
			m_NotifyRep[i].InsertColumn(0, "Time",LVCFMT_LEFT, 170);
			m_NotifyRep[i].InsertColumn(1, "Message",	LVCFMT_LEFT, 370);
			iLastNotification[i] = m_Notifications[i].begin();
		//}
		return TRUE;
	}
	else	
		return FALSE;
}

/*---------------------------------------------------------------------------*/
CString * CNotify::GetNotify(int dest)
{
	return &m_NotifyText[dest];
}

/*---------------------------------------------------------------------------*/
void CNotify::AddNotification(CString txt, int clientId)
{
	CString *tmp;
	char *c_time;
	XSTATUS stat;
	XUCHAR clientName[16];
	CString logStr;
	int dest = 0 ;

	time_t t=time(NULL);
	c_time = ctime(&t);
	c_time[strlen(c_time)-1] = '\0';
	tmp = new CString(c_time);
	m_Notifications[dest].push_back(*tmp);
	tmp = new CString(txt);
	m_Notifications[dest].push_back(*tmp);

	delete tmp ;
}

/*---------------------------------------------------------------------------*/
void CNotify::Refresh() 
{
	//for(int i = 0; i< NUM_DESTINATIONS; i++)
	//{
	int i = 0;
		int index;
		m_NotifyRep[i].DeleteAllItems();
		_sleep(1000);
		for (iLastNotification[i] = m_Notifications[i].begin();iLastNotification[i] < m_Notifications[i].end(); iLastNotification[i]++)
		{
			index = m_NotifyRep[i].GetItemCount();
			m_NotifyRep[i].InsertItem(index, *iLastNotification[i], index);
			iLastNotification[i]++;
			m_NotifyRep[i].SetItemText(index, 1, *iLastNotification[i]);
		}
		m_NotifyRep[i].SetColumnWidth(0, LVSCW_AUTOSIZE);
		m_NotifyRep[i].SetColumnWidth(1, LVSCW_AUTOSIZE);
		UpdateData(FALSE);
	//}
}

/*---------------------------------------------------------------------------*/
void CNotify::OnShowWindow(BOOL bShow, UINT nStatus) 
{
	CPropertyPage::OnShowWindow(bShow, nStatus);
	Refresh();		
}

/*---------------------------------------------------------------------------*/
void CNotify::OnSave() 
{	
	for (int i = 0; i< NUM_DESTINATIONS; i++)
	{
		FILE *fl;
		CString msg;
		CString fName;
		char fileName[20];
		sprintf_s(fileName,sizeof (fileName),"%s%d","XAPP_NOTIFICATIONS_",i);      
		
		CFileDialog flDlg(FALSE,"log",fileName,
			OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,"*.log",this);
		flDlg.DoModal();
		fName = flDlg.GetFileName();
	
		if (fName != "")
		{
			if (( fopen_s(&fl, fName, "wt"))==0)
			{
				vector<CString>::iterator it = m_Notifications[i].begin();
				while(it != m_Notifications[i].end())
				{
					CString str1 = *(it);
					it++;
					CString str2 = *(it);
					it++;
					fprintf(fl,"%s - %s\n", str1, str2);
				}
				fclose(fl);
				msg.Format("Log file saved under the name : %s",fName);
			}
			else	
			{
				AfxMessageBox("File cannot be opened.",MB_OK | MB_ICONEXCLAMATION, 0);
				msg.Format("Log file %s couldn't be saved",fName);
	
			}
		}	
	}
}

/*---------------------------------------------------------------------------*/
void CNotify::OnClear() 
{
	for(int i = 0; i< NUM_DESTINATIONS; i++)
	{
		m_NotifyRep[i].DeleteAllItems();
		m_Notifications[i].clear();		
	}
	UpdateData(FALSE);
}

/*---------------------------------------------------------------------------*/
void CNotify::OnRefresh() 
{
	Refresh();	
}
