// log.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "log.h"
#include <time.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif
/**********************************************************
***********************************************************/
//CLog *theLog;
/**********************************************************
***********************************************************/
/////////////////////////////////////////////////////////////////////////////
// CLog dialog
CLog::CLog()
	: CPropertyPage(CLog::IDD)
{
	//{{AFX_DATA_INIT(CLog)
	//}}AFX_DATA_INIT
}
/**********************************************************
***********************************************************/
void CLog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CLog)
	DDX_Control(pDX, IDC_REFRESH, m_Refresh);
	DDX_Control(pDX, IDC_LOGREPORT, m_LogRep);
	//}}AFX_DATA_MAP
}
/**********************************************************
***********************************************************/
BEGIN_MESSAGE_MAP(CLog, CDialog)
	//{{AFX_MSG_MAP(CLog)
	ON_BN_CLICKED(IDC_REFRESH, OnRefresh)
	ON_BN_CLICKED(IDC_SAVE, OnSave)
	ON_WM_SHOWWINDOW()
	ON_BN_CLICKED(IDC_BUTTONCLEAR, OnButtonclear)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()
/**********************************************************
***********************************************************/
/////////////////////////////////////////////////////////////////////////////
// CLog message handlers


/*---------------------------------------------------------------------------*/
BOOL CLog::OnInitDialog()
/*!<
  \Description: This function initializes the log CDialog with 3 columns - for
				the message (API with parameters), return status, and time.
  \Parameters: 			   
	  \- None
  \Returns: TRUE if (CDialog::OnInitDialog()) returned TRUE
\*---------------------------------------------------------------------------*/
{
	if (CDialog::OnInitDialog())
	{
		m_LogText = "";
		m_LogRep.InsertColumn(0, "Message",LVCFMT_LEFT, 170);
		m_LogRep.InsertColumn(1, "Status",	LVCFMT_LEFT, 370);
		m_LogRep.InsertColumn(2, "Time",LVCFMT_LEFT, 400);

		return TRUE;
	}
	else
		return FALSE;
}

/*---------------------------------------------------------------------------*/
CString * CLog::GetLog()
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	return &m_LogText;
}

/*---------------------------------------------------------------------------*/
void CLog::OnRefresh() 
/*!<
  \Description: This function Refreshes the log, and displays all the messages in 
				the actions log dialog
  \Parameters: 			   
	  \- None
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	int index;
	m_LogRep.DeleteAllItems();
	_sleep(1000);

	if (m_Messages.begin() == m_Messages.end())
		return;

	for (iLastMessage = m_Messages.end()-1, iLastStatus = m_Statuses.end()-1, iLastDate = m_Dates.end()-1;
		 iLastMessage >= m_Messages.begin() && iLastStatus >= m_Statuses.begin() && iLastDate >= m_Dates.begin();
		 iLastMessage--, iLastStatus--, iLastDate--)
	{
		index = m_LogRep.GetItemCount();
		m_LogRep.InsertItem(index, *iLastMessage, index);
	
		/* write the status */
		m_LogRep.SetItemText(index, 1, *iLastStatus); 
	
		/* write the time */
		m_LogRep.SetItemText(index, 2, *iLastDate);		
	}
	m_LogRep.SetColumnWidth(0, LVSCW_AUTOSIZE);
	m_LogRep.SetColumnWidth(1, LVSCW_AUTOSIZE);
	m_LogRep.SetColumnWidth(2, LVSCW_AUTOSIZE);
	UpdateData(FALSE);
}

/*---------------------------------------------------------------------------*/
void CLog::AddToLog(CString txt)
/*!<
  \Description: Adds a given string to the messages vector
  \Parameters: 			   
	  \- txt	-	the string to be added to the log
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	CString *tmp;
	char *c_time;
	
	/* add the message string*/
	tmp = new CString(txt);
	m_Messages.push_back(*tmp);
	delete tmp ;

	/* add the status (N/A) string*/
	tmp = new CString("N/A");
	m_Messages.push_back(*tmp);
	delete tmp ;

	/* add the time string*/
	time_t t=time(NULL);
	c_time = ctime(&t);
	c_time[strlen(c_time)-1] = '\0';
	tmp = new CString(c_time);
	m_Messages.push_back(*tmp);
	delete tmp;	
}


/*---------------------------------------------------------------------------*/
void CLog::AddToLog(CString msg, ULONG status)
/*!<
  \Description: Adds a given string and to the messages vector, and a
  \Parameters: 			   
	  \- txt	-	the string to be added to the log
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	CString *tmp;
	char *c_time;
	char statStr[8];
	
	itoa(status,statStr,16);

	/* add the message string*/
	tmp = new CString(msg);
	m_Messages.push_back(*tmp);
	delete tmp;

	/* add the status string*/
	tmp = new CString(statStr);
	m_Statuses.push_back(*tmp);
	delete tmp;

	/* add the time string*/
	time_t t=time(NULL);
	c_time = ctime(&t);
	c_time[strlen(c_time)-1] = '\0';
	tmp = new CString(c_time);
	m_Dates.push_back(*tmp);
	
	delete tmp;
}

/*---------------------------------------------------------------------------*/
CLog::~CLog()
/*!<
  \Description: Destructor
  \Parameters: 			   
	  \- None
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	m_Messages.clear();
	m_Statuses.clear();
	m_Dates.clear();
}

/*---------------------------------------------------------------------------*/
void CLog::OnSave() 
/*!<
  \Description: Save the actions log to a file
  \Parameters: 			   
	  \- None
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	FILE *fl;
	CString msg;
	CString fName;
	CFileDialog flDlg(FALSE,"log","XTV_QC_TESTAPP_LOG",
		OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,"*.log",this);
	flDlg.DoModal();
	fName = flDlg.GetFileName();

	if (fName != "")
	{
		if ((fopen_s(&fl, fName, "wt"))==0)
		{
			vector<CString>::iterator it1 = m_Messages.begin();
			vector<CString>::iterator it2 = m_Statuses.begin();
			vector<CString>::iterator it3 = m_Dates.begin();
			while(it1 != m_Messages.end() && it2 != m_Statuses.end() && it3 != m_Dates.end())
			{
				CString str1 = *(it1);
				it1++;
				CString str2 = *(it2);
				it2++;
				CString str3 = *(it3);
				it3++;
				fprintf(fl,"%s - %s - %s\n",*str1,*str2, *str3);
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

/*---------------------------------------------------------------------------*/
void CLog::OnShowWindow(BOOL bShow, UINT nStatus) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	CDialog::OnShowWindow(bShow, nStatus);
	this->m_Refresh.PostMessage(BM_CLICK);	
}

/*---------------------------------------------------------------------------*/
void CLog::OnButtonclear()
/*!<
  \Description: Clears the log dialog, erases the vectors of information
  \Parameters: 			   
	  \- None
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	int index;
	m_LogRep.DeleteAllItems();
	m_Messages.clear();
	m_Statuses.clear();
	m_Dates.clear();
      
	UpdateData(FALSE);
}
