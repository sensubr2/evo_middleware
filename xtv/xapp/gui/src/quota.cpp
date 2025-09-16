// Quota.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "testappl_dlg.h"
#include "quota.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CQuota property page
//TODO : IF@NDS: to take back when sometime in th future.
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV__

IMPLEMENT_DYNCREATE(CQuota, CPropertyPage)

CQuota::CQuota() : CPropertyPage(CQuota::IDD)
{
    m_CatalogHandle = XCATHANDLE_ILLEGAL;
    memset(m_ProgHandle,0,sizeof(m_ProgHandle));
	//{{AFX_DATA_INIT(CQuota)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}

CQuota::~CQuota()
{
}

void CQuota::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CQuota)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CQuota, CPropertyPage)
	//{{AFX_MSG_MAP(CQuota)
	ON_WM_TIMER()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CQuota message handlers
BOOL CQuota::OnInitDialog()
{
	CDialog::OnInitDialog();
	int dest;

	dest = theApp.GetAppWindow()->GetDestination();
    
    m_CatalogHandle = theApp.GetCatalogHandle(dest);
    m_RecordingList=(CListCtrl*)GetDlgItem(IDC_RECORDING_LIST);
    DisplayTitles();

	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CQuota::DisplayTitles()
{ 
    m_RecordingList->InsertColumn(0, "Quota",LVCFMT_LEFT, 50);
    m_RecordingList->InsertColumn(1, "Notification",LVCFMT_LEFT, 180);
	m_RecordingList->InsertColumn(2, "Name",		LVCFMT_LEFT, 120);
	m_RecordingList->InsertColumn(3, "Status",LVCFMT_LEFT, 80);	
	m_RecordingList->InsertColumn(4, "Size(KB)",	LVCFMT_LEFT, 80);	
	m_RecordingList->InsertColumn(5, "Free Size(KB)",	LVCFMT_LEFT, 80);
    m_RecordingList->InsertColumn(6, "Warning Limit Size(KB)",	LVCFMT_LEFT, 80);
    
}

void CQuota::OnTimer(UINT nIDEvent) 
{
	// TODO: Add your message handler code here and/or call default
	
	CPropertyPage::OnTimer(nIDEvent);
}
XULONG CQuota::GetMaxActualItems()
{
	XSTATUS	status;
	XULONG	curNumItems = 2;

  /* status = Debug037GetCatalogItems(m_CatalogHandle,
                                    E_XFILTER_NONE,
                                    E_XSORT_TIME,
                                    m_ProgHandle,
                                    &curNumItems);
   curNumItems = (XSTATUS_OK == status) ? curNumItems : 0;*/
   return curNumItems; 
}

#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */

