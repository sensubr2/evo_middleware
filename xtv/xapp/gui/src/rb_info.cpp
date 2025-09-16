// RBInfo.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "rb_info.h"
#include "testappl_dlg.h"

extern "C" {}

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CRBInfo dialog

/*---------------------------------------------------------------------------*/
CRBInfo::CRBInfo(CWnd* pParent /*=NULL*/)
	: CDialog(CRBInfo::IDD, pParent)

/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	//{{AFX_DATA_INIT(CRBInfo)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}

/*---------------------------------------------------------------------------*/
CRBInfo::CRBInfo(SchedPage *sPage,CWnd* pParent /*= NULL */)
 : CDialog(CRBInfo::IDD, pParent)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
}

/*---------------------------------------------------------------------------*/
void CRBInfo::DoDataExchange(CDataExchange* pDX)
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CRBInfo)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CRBInfo, CDialog)
	//{{AFX_MSG_MAP(CRBInfo)
	ON_BN_CLICKED(IDC_SAVEALL, OnSaveall)
	ON_BN_CLICKED(IDC_SAVEMARKED, OnSavemarked)
	ON_BN_CLICKED(IDC_CANCEL, OnCancel)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CRBInfo message handlers

/*---------------------------------------------------------------------------*/
CRBInfo::~CRBInfo()
/*!<
  \Description: Destructor
  \Parameters: 			   
	  \- None
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	int index ;
	
	for ( index = 0; index < m_NumEvents; index++ )
	{
		delete m_chkEvents[index] ;
	}
}

/*---------------------------------------------------------------------------*/
BOOL CRBInfo::OnInitDialog() 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	CDialog::OnInitDialog();

	XSTATUS				status;
	char				check_name[32] ;
	XPVR_RB_INFO		rb_info;
	int				index;
	XUCHAR			rb_event_name[32] ;

	memset (&rb_info, 0, sizeof(XPVR_RB_INFO));
	
	status = XAPP_RB_GetReviewBufferInfo ( &rb_info ) ;
	
	if ( status != X_OK )
		return TRUE ; 

	m_NumEvents = rb_info.num_items;

	status = XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat");
	
	for ( index = 0; index < m_NumEvents; index++)
	{
		m_rbProgs[index] = XPROGHANDLE_ILLEGAL ;

		status = XAPP_RB_GetItem ( index, &m_rbProgs[index] , (XUCHAR*)check_name ) ;
	
		if ( status == XSTATUS_OK )
		{
		
			m_chkEvents[index] = new CButton ;
			m_chkEvents[index]->Create ( check_name , 
									 WS_CHILD | WS_VISIBLE | 
									 BS_AUTOCHECKBOX | BS_LEFTTEXT ,
									 CRect ( 20, 40 + index*20, 140, 55 + index*20) , 
									 this, 0x11+index ) ;	
		}	
	}		
		
	status = XAPP_RB_CATALOG_Close () ;
		
	return TRUE;
}


/*---------------------------------------------------------------------------*/
void CRBInfo::OnSaveall() 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;

	for (int index = 0; index < m_NumEvents; index++)
	{
		status = XAPP_RB_SaveItem ( m_rbProgs[index] ) ;
	}	

	OnOK();
}	


/*---------------------------------------------------------------------------*/
void CRBInfo::OnSavemarked () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	int button_id ;
	int index ;

	for ( index = 0; index < m_NumEvents; index++ )
	{		 
		button_id = m_chkEvents[index]->GetDlgCtrlID () ;
		if (IsDlgButtonChecked ( button_id ) )  
		{
			SaveFromRB ( m_rbProgs[index] ) ;
		}
	}

	OnOK();
}


/*---------------------------------------------------------------------------*/
void CRBInfo::SaveFromRB ( XPROGHANDLE prog_handle )
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{

	XSTATUS		status ;
	bool		do_finish ;
	
	status = XAPP_RB_SaveItem ( prog_handle ) ; 

	/* check conflicts */
	do_finish = theApp.GetCatalogPage()->CheckConflicts ( prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING ) ;
   
	status = XAPP_CTLG_FinishProcess ( prog_handle, (XBOOL) do_finish ) ;
}


/*---------------------------------------------------------------------------*/
void CRBInfo::OnCancel () 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{	
	CDialog::OnCancel() ;
}


