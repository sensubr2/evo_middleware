
// scripts.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "testappl_dlg.h"
#include "scripts.h"

extern "C"
{
#include "scripts_xapp.h"
}

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// scripts property page

IMPLEMENT_DYNCREATE(scripts, CPropertyPage)

scripts::scripts() : CPropertyPage(scripts::IDD)
{
	//{{AFX_DATA_INIT(scripts)
	//}}AFX_DATA_INIT
}

scripts::~scripts()
{
}

void scripts::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(scripts)
	DDX_Control(pDX, IDC_SCRIPTS_COMBO, m_ScriptsCombo);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(scripts, CPropertyPage)
	//{{AFX_MSG_MAP(scripts)
	ON_BN_CLICKED(IDC_RUN_SCRIPT, OnRunScript)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// scripts message handlers

BOOL scripts::OnInitDialog ()
{
	CDialog::OnInitDialog () ;
	m_ScriptsCombo.AddString ("Set of scripts") ;
	m_ScriptsCombo.AddString ("XTV sanity") ;
	m_ScriptsCombo.AddString ("MDI sanity") ;
	m_ScriptsCombo.AddString ("RB sanity") ;
	m_ScriptsCombo.AddString ("ON scripts") ;
	m_ScriptsCombo.AddString ("STRESS scripts") ;
	m_ScriptsCombo.AddString ("RB regression") ;
	m_ScriptsCombo.AddString ("MR basic") ;
	m_ScriptsCombo.AddString ("Playback_basic") ;
	m_ScriptsCombo.AddString ("New scripts") ;	
	m_ScriptsCombo.AddString ("RCM regression") ;	
	m_ScriptsCombo.AddString ("MDI stress scripts") ;	
	m_ScriptsCombo.AddString ("PVR component testing") ;
	m_ScriptsCombo.AddString ("Free scripts set") ;
        m_ScriptsCombo.AddString ("PDB_scripts set") ;
	m_ScriptsCombo.AddString ("Demo script") ;
	m_ScriptsCombo.AddString ("ScriptTemp1") ;
	m_ScriptsCombo.AddString ("ScriptTemp2") ;
	m_ScriptsCombo.AddString ("ScriptTemp3") ;
	m_ScriptsCombo.AddString ("ScriptTemp4") ;
	m_ScriptsCombo.AddString ("ScriptTemp5") ;
	m_ScriptsCombo.AddString ("ScriptTemp6") ;
	m_ScriptsCombo.AddString ("ScriptTemp7") ;
	m_ScriptsCombo.AddString ("ScriptTemp8") ;
	m_ScriptsCombo.AddString ("ScriptTemp9") ;
	m_ScriptsCombo.AddString ("ScriptTemp10") ;

	UpdateData () ;

	return TRUE ;
}

/*---------------------------------------------------------------------------*/
void scripts::OnRunScript() 
/*!<
  \Description: Runs the chosen script
  \Parameters: 			 
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	/* set the notifications to be handled by the script */
	theApp.GetAppWindow()->SetScriptOn ( true ) ; 
	REPORT_InitReport ();
	xapp_state= PROCESSING;
	
	switch ( m_ScriptsCombo.GetCurSel () )
	{
    case SET_SCRIPTS:
		Set_scripts();
		break ;
	case  XTV_SANITY:
		XTV_sanity();
		break ;  	
	case MDI_SANITY:
		MDI_sanity();
		break ;  	
	case RB_SANITY:
		RB_sanity();
		break ;
   case ON_SCRIPTS:
		ON_scripts();
		break ;
	case STRESS_SCRIPTS:
		Stress_scripts();
		break ;
	case RB_REGRESSION:
		RB_regression();
		break ;
	case MR_BASIC:
		MR_basic();
		break ;	
	case PLAYBACK_BASIC:
		Playback_basic();
		break ;	
	case NEW_SCRIPTS:
		New_scripts();
		break ;		
	case RCM_REGRESSION:
		RCM_regression();
		break ;
	case MDI_STRESS_SCRIPTS:
		MDI_stress_scripts();
		break ;
	case PVR_COMPONENT_TESTING:
		PVR_component_testing();
		break ;
	case FREE_SCRIPTS_SET:
		Free_scripts_set ( ) ;
		break ;
#if defined (XAPP_WITH_PDB)
	case PDB_SCRIPTS_SET:
		PDB_scripts_set ( ) ;
		break ;
#endif
	case DEMO_SCRIPT:
		Demo_script();
		break ;
	case SCRIPT_TEMP_1:
		REPORT_InitTestSet("");
		script_temp_1();
		break ;
	case SCRIPT_TEMP_2:
		REPORT_InitTestSet("");
		script_temp_2();
		break ;
	case SCRIPT_TEMP_3:
		REPORT_InitTestSet("");
		script_temp_3();
		break ;
	case SCRIPT_TEMP_4:
		REPORT_InitTestSet("");
		script_temp_4();
		break ;
	case SCRIPT_TEMP_5:
		REPORT_InitTestSet("");
		script_temp_5();
		break ;
	case SCRIPT_TEMP_6:
		REPORT_InitTestSet("");
		script_temp_6();
		break ;
	case SCRIPT_TEMP_7:
		REPORT_InitTestSet("");
		script_temp_7();
		break ;
	case SCRIPT_TEMP_8:
		REPORT_InitTestSet("");
		script_temp_8();
		break ;
	case SCRIPT_TEMP_9:
		REPORT_InitTestSet("");
		script_temp_9();
		break ;
	case SCRIPT_TEMP_10:
		REPORT_InitTestSet("");
		script_temp_10();
		break ; 
	case Recording_Tests:
		REPORT_InitTestSet("");
		RecordingTests();
		break ; 
	case Append_Tests:
		REPORT_InitTestSet("");
		AppendTests();
		break ; 
	}

	REPORT_TermReport ();
	REPORT_DisplayReport (XTRUE);
	/* set the notifications to be handled by the user */
	theApp.GetAppWindow()->SetScriptOn ( false ) ; 
	xapp_state=RUNNING;
}



