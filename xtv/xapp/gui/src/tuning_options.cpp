// tuning_options.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "tuning_options.h"
#include "testappl_dlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// tuning_options dialog

tuning_options::tuning_options(CWnd* pParent /*=NULL*/)
	: CDialog(tuning_options::IDD, pParent)
{
	//{{AFX_DATA_INIT(tuning_options)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void tuning_options::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(tuning_options)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(tuning_options, CDialog)
	//{{AFX_MSG_MAP(tuning_options)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// tuning_options message handlers

/*---------------------------------------------------------------------------*/
tuning_options::~tuning_options()
/*!<
  \Description: Destructor
  \Parameters: 			   
	  \- None
  \Returns: None
\*---------------------------------------------------------------------------*/
{	int i ;

	for ( i = 0; i < tuningOptions.tune_options_num; i++ )		
	{
		delete m_chkChannels[i] ;

	}
}

/*---------------------------------------------------------------------------*/
BOOL tuning_options::OnInitDialog ( void )
/*!<
  \Description: Currently supports only RCM projects (PVOD, DD)
  \Parameters: 			   
	  \- 
  \Returns:  
\*---------------------------------------------------------------------------*/
{
	CDialog::OnInitDialog();

	XSTATUS		status ;
	XLOCATOR	xdec ;
	int			i;	
	char		check_name[15] ;
	XUSHORT		channel, service_id, network_id, transport_id_local;

	memset ( &tuningOptions,0, sizeof(XRCM_TUNE_OPTIONS) ) ;

	status = XAPP_RCM_GetTuneOptions ( &tuningOptions ) ;
	
	switch (tuningOptions.state )
	{
	
	case ( E_XRCM_TUNE_OPTION_STATE_NO_OPTION ) :
		AfxMessageBox ( "There is no tuning options, there will be no live", MB_OK ) ;
		OnOK () ;
		break ;
	
	case ( E_XRCM_TUNE_OPTION_STATE_SPECIFIC_OPTIONS ) :
		
		for ( i = 0; i < tuningOptions.tune_options_num; i++ )
		{
			memset ( check_name, 0, sizeof(check_name) ) ;		
			   
		#if defined (XTVSER_CONFIG_PROJECT_MOR)
			/*We need to print in check boxes pseudo channel key on MOR, not service */
 		     status = GetPseudoChannelByXlocator(&channel, tuningOptions.tune_options_list[i]);
		#else
			 status = GetChannelByXlocator (&channel, tuningOptions.tune_options_list[i]);
		#endif
			sprintf_s ( check_name, sizeof (check_name),"channel %d", channel ) ;			
			m_chkChannels[i] = new CButton ;
			m_chkChannels[i]->Create(check_name, WS_CHILD | WS_VISIBLE | 
										BS_AUTOCHECKBOX | BS_LEFTTEXT,
										CRect(20, 40+i*20, 140, 55 + i * 20), 
										this, 0x11+i ) ;
		}

		break ;

	case ( E_XRCM_TUNE_OPTION_STATE_ANY ) :
		AfxMessageBox ( "this is currently not supported" ) ;
		break ;
	}

	return TRUE ;
}


/*---------------------------------------------------------------------------*/
void tuning_options::OnOK ( void ) 
/*!<
  \Description: Closes the tuning_options dialog, with start live on the selected channel
				If no checkbox is checked, no live starts
  \Parameters: 			   
	  \- None
  \Returns:  None
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ;	
	XUSHORT channel ;
	int		button_id ;
	int		index ;

	for( index = 0; index < tuningOptions.tune_options_num; index++ )
	{	
		button_id = m_chkChannels[index]->GetDlgCtrlID () ;

		/* tune to this channel */
		if ( IsDlgButtonChecked ( button_id ) )  
		{		
			/* start live */
			
#if defined (XTVSER_CONFIG_PROJECT_MOR)
			/*We need to pass to  XAPP_LIVE_Viewing pseudo channel key on MOR, not service */
 		     status = GetPseudoChannelByXlocator(&channel, tuningOptions.tune_options_list[index]);
#else
			 status = GetChannelByXlocator (&channel, tuningOptions.tune_options_list[index]);
#endif
			
			XAPP_LIVE_Viewing ( channel ) ; 						
			continue;
		}
	}

	CDialog::OnOK();
}
