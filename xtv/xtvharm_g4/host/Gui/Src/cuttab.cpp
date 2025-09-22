// cuttab.cpp : implementation file
//

#include "stdafx.h"
#include "..\inc\harmonizer.h"
#include "..\inc\cuttab.h"
#include <windows.h>
#include <conio.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CutTab property page

IMPLEMENT_DYNCREATE(CutTab, CPropertyPage)

CutTab::CutTab() : CPropertyPage(CutTab::IDD)
{
	//{{AFX_DATA_INIT(CutTab)
		// NOTE: the ClassWizard will add member initialization here
	m_edit_cutTimeOffset                 = 5000;
	m_edit_cutSlaveTimeOffset            = 5000;
	m_edit_divideTimeOffset              = 5000;
	m_edit_divideSlaveTimeOffset         = 5000;
	m_edit_autoTimeOffsetOnce            = 0;
	m_edit_autoSlaveTimeOffsetOnce       = 0;
	m_edit_autoDivideTimeOffsetOnce      = 0;
	m_edit_autoSlaveDivideTimeOffsetOnce = 0;
    m_edit_elapse_btw_cut                = 5000;
	m_edit_elapse_btw_cut_slave          = 5000;
	m_edit_elapse_btw_divide             = 5000;
	m_edit_elapse_btw_divide_slave       = 5000;
	m_edit_baseCutTimeOffset             = 0;
	m_edit_baseCutSlaveTimeOffset        = 0;
	m_edit_baseDivideTimeOffset          = 0;
	m_edit_baseDivideSlaveTimeOffset     = 0;
	m_edit_base_dir_name_cut             = _T("A:\\R");
	m_edit_base_dir_name_cut_slave       = _T("A:\\R");
	m_edit_base_dir_name_divide          = _T("A:\\R");
	m_edit_base_dir_name_divide_slave    = _T("A:\\R");
	m_edit_base_dir_name_time_base       = _T("A:\\R");
	m_edit_base_dir_name_duration        = _T("A:\\R");
	m_edit_new_dir_name                  = _T("A:\\R");
	m_edit_new_dir_name_slave            = _T("A:\\R");
	m_btn_automatic                      = FALSE;
	m_btn_automatic_slave                = FALSE;
	m_btn_automatic_divide               = FALSE;
	m_btn_automatic_divide_slave         = FALSE;
	m_automatic_cut_flag                 = FALSE;
	m_automatic_slave_cut_flag           = FALSE;
	m_automatic_divide_flag              = FALSE;
	m_automatic_slave_divide_flag        = FALSE;

	//}}AFX_DATA_INIT
}

CutTab::~CutTab()
{
}

void CutTab::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CutTab)

	DDX_Control(pDX, IDC_CHECK_AUTOMATIC2, m_auto_check_box_control);
	DDX_Control(pDX, IDC_CHECK_AUTOMATIC_SLAVE, m_auto_slave_check_box_control);
	DDX_Control(pDX, IDC_CHECK_AUTOMATIC_DIVIDE, m_auto_divide_check_box_control);
	DDX_Control(pDX, IDC_CHECK_AUTOMATIC_DIVIDE_SLAVE, m_auto_divide_slave_check_box_control);
	
	DDX_Control(pDX, IDC_CUT_BUTTON, m_btn_cut);
	DDX_Control(pDX, IDC_CUT_BUTTON_SLAVE, m_btn_cut_slave);
	DDX_Control(pDX, IDC_DIVIDE_BUTTON, m_btn_divide);
	DDX_Control(pDX, IDC_DIVIDE_BUTTON_SLAVE, m_btn_divide_slave);
	
	DDX_Control(pDX, IDC_RESET_BUTTON, m_btn_reset);
	DDX_Control(pDX, IDC_DURATION_BUTTON, m_btn_duration);

    DDX_Text(pDX, IDC_EDIT_BASE_DIR_NAME_CUT, m_edit_base_dir_name_cut);
	DDX_Text(pDX, IDC_EDIT_BASE_DIR_NAME_CUT_SLAVE, m_edit_base_dir_name_cut_slave);
	DDX_Text(pDX, IDC_EDIT_BASE_DIR_NAME_DIVIDE, m_edit_base_dir_name_divide);
	DDX_Text(pDX, IDC_EDIT_BASE_DIR_NAME_DIVIDE_SLAVE, m_edit_base_dir_name_divide_slave);
	
    DDX_Text(pDX, IDC_EDIT_BASE_DIR_NAME_TIME_BASE, m_edit_base_dir_name_time_base);
	DDX_Text(pDX, IDC_EDIT_BASE_DIR_NAME_DURATION, m_edit_base_dir_name_duration);
	DDX_Text(pDX, IDC_EDIT_NEW_DIR_NAME_DIVIDE, m_edit_new_dir_name);
	DDX_Text(pDX, IDC_EDIT_NEW_DIR_NAME_DIVIDE_SLAVE, m_edit_new_dir_name_slave);
	
	DDX_Text(pDX, IDC_ELAPSE_BETWEEN_CUT, m_edit_elapse_btw_cut);
	DDV_MinMaxLong(pDX, m_edit_elapse_btw_cut, 5000, 1000000000);
	DDX_Text(pDX, IDC_ELAPSE_BETWEEN_CUT_SLAVE, m_edit_elapse_btw_cut_slave);
	DDV_MinMaxLong(pDX, m_edit_elapse_btw_cut_slave, 5000, 1000000000);
	
	DDX_Text(pDX, IDC_ELAPSE_BETWEEN_DIVIDE, m_edit_elapse_btw_divide);
	DDV_MinMaxLong(pDX, m_edit_elapse_btw_divide, 5000, 1000000000);
	DDX_Text(pDX, IDC_ELAPSE_BETWEEN_DIVIDE_SLAVE, m_edit_elapse_btw_divide_slave);
	DDV_MinMaxLong(pDX, m_edit_elapse_btw_divide_slave, 5000, 1000000000);


	
    DDX_Text(pDX, IDC_EDIT_OFFSET, m_edit_cutTimeOffset);
	DDV_MinMaxLong(pDX, m_edit_cutTimeOffset, 5000, 1000000000);
	DDX_Text(pDX, IDC_EDIT_OFFSET_SLAVE, m_edit_cutSlaveTimeOffset);
	DDV_MinMaxLong(pDX, m_edit_cutSlaveTimeOffset, 5000, 1000000000);

	DDX_Text(pDX, IDC_EDIT_OFFSET_DIVIDE, m_edit_divideTimeOffset);
	DDV_MinMaxLong(pDX, m_edit_divideTimeOffset, 5000, 1000000000);
	DDX_Text(pDX, IDC_EDIT_OFFSET_DIVIDE_SLAVE, m_edit_divideSlaveTimeOffset);
	DDV_MinMaxLong(pDX, m_edit_divideSlaveTimeOffset, 5000, 1000000000);

	

	DDX_Text(pDX, IDC_EDIT_BASE_OFFSET_CUT, m_edit_baseCutTimeOffset);
	DDX_Text(pDX, IDC_EDIT_BASE_OFFSET_CUT_SLAVE, m_edit_baseCutSlaveTimeOffset);
	
	DDX_Text(pDX, IDC_EDIT_BASE_OFFSET_DIVIDE, m_edit_baseDivideTimeOffset);
	DDX_Text(pDX, IDC_EDIT_BASE_OFFSET_DIVIDE_SLAVE, m_edit_baseDivideSlaveTimeOffset);
	

	DDX_Check(pDX, IDC_CHECK_AUTOMATIC2, m_btn_automatic);
	DDX_Check(pDX, IDC_CHECK_AUTOMATIC_SLAVE, m_btn_automatic_slave);
	DDX_Check(pDX, IDC_CHECK_AUTOMATIC_DIVIDE, m_btn_automatic_divide);
	DDX_Check(pDX, IDC_CHECK_AUTOMATIC_DIVIDE_SLAVE, m_btn_automatic_divide_slave);
	

	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CutTab, CPropertyPage)
	//{{AFX_MSG_MAP(CutTab)
	ON_BN_CLICKED(IDC_CUT_BUTTON, OnCutButton)
	ON_BN_CLICKED(IDC_DIVIDE_BUTTON, OnDivideButton)
	ON_BN_CLICKED(IDC_CHECK_AUTOMATIC2, OnCheckAutomatic)
	ON_BN_CLICKED(IDC_RESET_BUTTON, OnResetButton)
	ON_BN_CLICKED(IDC_DURATION_BUTTON, OnDurationButton)
	ON_BN_CLICKED(IDC_CUT_BUTTON_SLAVE, OnCutButtonSlave)
	ON_BN_CLICKED(IDC_CHECK_AUTOMATIC_SLAVE, OnCheckAutomaticSlave)
	ON_BN_CLICKED(IDC_CHECK_AUTOMATIC_DIVIDE, OnCheckAutomaticDivide)
	ON_BN_CLICKED(IDC_DIVIDE_BUTTON_SLAVE, OnDivideButtonSlave)
	ON_BN_CLICKED(IDC_CHECK_AUTOMATIC_DIVIDE_SLAVE, OnCheckAutomaticDivideSlave)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CutTab message handlers
/*===========================================================================*/
void CutTab::ltoc(XULONG in, XUCHAR *out)
{
    XUCHAR ret[4];

    if (out == NULL)
        return;

    ret[3] = (XUCHAR) in & 0x000000FF;
    ret[2] = (XUCHAR) ((in) >> 8);
    ret[1] = (XUCHAR) ((in) >> 16);
    ret[0] = (XUCHAR) ((in) >> 24);
	memcpy (out, ret, 4); 

	return;
}
/*===========================================================================*/
void CutTab::stoc(XUSHORT in, XUCHAR *out)
{
    XUCHAR ret[4];

    if (out == NULL)
        return;

    ret[1] = (XUCHAR) in & 0x000000FF;
    ret[0] = (XUCHAR) ((in) >> 8);
	memcpy (out, ret, 2);

	return;
}
/*===========================================================================*/
/////////////////////////////////////////////////////////////////////////////
// CutTab message handlers

void CutTab::OnCutButton() 
{
	XUCHAR	 msg_data[MSG_LEN];
	int		 offset = 0, origin =0;

	/* Update tab data entries, and check the edit entry inputs inserted bty the user*/
	if(!UpdateData(TRUE))
		return;

	/* checking the file directory input insert by the user */
	if(!CheckAutoSectionInput(m_edit_base_dir_name_cut))
	{
		return;
	}

	/* offset for cut */
	ltoc((m_edit_cutTimeOffset + m_edit_baseCutTimeOffset), &msg_data[offset]);
	offset += 4;

	/* is cut from begin of file*/
	ltoc(origin, &msg_data[offset]);
	offset += 4;

	/* copy the dir name to msg_data buffer that should send to target*/
	memcpy(&msg_data[offset],m_edit_base_dir_name_cut.GetBuffer(50),50);

	/* Sending the cut request to Target*/
	int res = SendMessageToIRD(5, MSG_LEN, 13, 0, msg_data, 1);
	if(!msg_data[0] || res)
	{
        /* if the request fails at the target side we inform the user and return*/
		MessageBox("Execution failed At Target!",NULL,MB_ICONHAND | MB_OK);
		return;
	}	
	
}
/*-------------------------------------------------------------*/
void CutTab::OnCutButtonSlave() 
{
	XUCHAR	  msg_data[MSG_LEN];
	int		  offset = 0, origin =0;

	/* Update tab data entries, and check the edit entry inputs inserted bty the user*/
	if(!UpdateData(TRUE))
		return;

	/* checking the file directory input insert by the user */
	if(!CheckAutoSectionInput(m_edit_base_dir_name_cut_slave))
	{
		return;
	}

	/* offset for cut */
	ltoc((m_edit_cutSlaveTimeOffset + m_edit_baseCutSlaveTimeOffset), &msg_data[offset]);
	offset += 4;

	/* is cut from begin of file*/
	ltoc(origin, &msg_data[offset]);
	offset += 4;

	/* copy the dir name to msg_data buffer that should send to target*/
	memcpy(&msg_data[offset],m_edit_base_dir_name_cut_slave.GetBuffer(50),50);

	/* Sending the cut request to Target*/
	int res = SendMessageToIRD(5, MSG_LEN, 13, 0, msg_data, 1);
	if(!msg_data[0] || res)
	{
        /* if the request fails at the target side we inform the user and return*/
		MessageBox("Execution failed At Target!",NULL,MB_ICONHAND | MB_OK);
		return;
	}	
}

/*===========================================================================*/
void CutTab::OnDivideButton() 
{
	XUCHAR	  msg_data[MSG_LEN];
	int	  	  offset = 0, origin =0;

	/* Update tab data entries, and check the edit entry inputs inserted bty the user*/
	if(!UpdateData(TRUE))
		return;

	/* checking the files directory input insert by the user */
	if(!CheckAutoSectionInput(m_edit_base_dir_name_divide))
	{
		return;
	}
	if(!CheckAutoSectionInput(m_edit_new_dir_name))
	{
		return;
	}

	/* offset for cut */
	ltoc((m_edit_divideTimeOffset + m_edit_baseDivideTimeOffset), &msg_data[offset]);
	offset += 4;

	/* is cut from begin of file*/
	ltoc(origin, &msg_data[offset]);
	offset += 4;

	/* copy to msg_data buffer the base directory name*/
	memcpy(&msg_data[offset],m_edit_base_dir_name_divide.GetBuffer(50),50);
    offset += 50;

	/* copy to msg_data buffer the new directory name to create*/
	memcpy(&msg_data[offset],m_edit_new_dir_name.GetBuffer(50),50);
	
	/* Sending the cut request to Target*/
	int res = SendMessageToIRD(5, MSG_LEN, 14, 0, msg_data, 1);
	if(!msg_data[0] || res)
	{
       /* if the request fails at the target side we inform the user and return*/
		MessageBox("Execution failed At Target!",NULL,MB_ICONHAND | MB_OK);
		return;
	}	
}

/*-------------------------------------------------------------*/
void CutTab::OnDivideButtonSlave() 
{
	XUCHAR	  msg_data[MSG_LEN];
	int	  	  offset = 0, origin =0;

	/* Update tab data entries, and check the edit entry inputs inserted bty the user*/
	if(!UpdateData(TRUE))
		return;

	/* checking the files directory input insert by the user */
	if(!CheckAutoSectionInput(m_edit_base_dir_name_divide_slave))
	{
		return;
	}
	if(!CheckAutoSectionInput(m_edit_new_dir_name_slave))
	{
		return;
	}

	/* offset for cut */
	ltoc((m_edit_divideSlaveTimeOffset + m_edit_baseDivideSlaveTimeOffset), &msg_data[offset]);
	offset += 4;

	/* is cut from begin of file*/
	ltoc(origin, &msg_data[offset]);
	offset += 4;

	/* copy to msg_data buffer the base directory name*/
	memcpy(&msg_data[offset],m_edit_base_dir_name_divide_slave.GetBuffer(50),50);
    offset += 50;

	/* copy to msg_data buffer the new directory name to create*/
	memcpy(&msg_data[offset],m_edit_new_dir_name_slave.GetBuffer(50),50);
	
	/* Sending the cut request to Target*/
	int res = SendMessageToIRD(5, MSG_LEN, 14, 0, msg_data, 1);
	if(!msg_data[0] || res)
	{
       /* if the request fails at the target side we inform the user and return*/
		MessageBox("Execution failed At Target!",NULL,MB_ICONHAND | MB_OK);
		return;
	}	
}

/*===========================================================================*/
void CutTab::OnCheckAutomatic() 
{
    DWORD   dwThreadId, dwThrdParam = 1; 
    HANDLE  hThread; 

	/* Update tab data entries, and check the edit entry inputs inserted bty the user*/
	if(!UpdateData(TRUE))
	{
		m_auto_check_box_control.SetCheck(false);
		return;
	}
	
	/* The check box is checked and we start the automatic cut thread*/
	if (m_btn_automatic == TRUE)
	{
		/* checking the file directory input insert by the user */
		if(!CheckAutoSectionInput(m_edit_base_dir_name_cut))
		{
			m_auto_check_box_control.SetCheck(false);
			/* file directory is empty so we don't create the task*/
			return;
		}

		/* user input is valid so we initilized flags, Disable entries and create the thread*/
		m_automatic_cut_flag = true;
		DisableAutoCutSection();
		/* 
		   In order to avoid influence of reassign m_edit_autoTimeOffset each time UpdateData
		   is called, m_edit_autoTimeOffsetOnce is initilized only once according to user input
           We initilize m_edit_autoTimeOffsetOnce only the check box is true - only when start test
		*/
		m_edit_autoTimeOffsetOnce = m_edit_cutTimeOffset;

		/* Create the thread that will operate the auto cut job*/
		hThread = CreateThread( 
			NULL,                        // no security attributes 
			0,                           // use default stack size  
			CutTab::ThreadCutFunc,      // thread function 
			this,                        // argument to thread function 
			0,                           // use default creation flags 
			&dwThreadId);                // returns the thread identifier 

		// Check the return value for success. 
		if (hThread == NULL) 
		{
			MessageBox("Thread Execution failed!",NULL,MB_ICONHAND | MB_OK);
			return;
		}
		else 
		{
		  _getch();
		  CloseHandle( hThread );
		}
	}
	/* The check box is unchecked and we stop the cut task*/
	else
	{
		m_automatic_cut_flag = false;
		EnableAutoCutSection();
	}
}

/*===========================================================================*/

void CutTab::OnCheckAutomaticSlave() 
{
    DWORD   dwThreadId, dwThrdParam = 1; 
    HANDLE  hThread; 

	/* Update tab data entries, and check the edit entry inputs inserted bty the user*/
	if(!UpdateData(TRUE))
	{
		m_auto_slave_check_box_control.SetCheck(false);
		return;
	}
	
	/* The check box is checked and we start the automatic cut thread*/
	if (m_btn_automatic_slave == TRUE)
	{
		/* checking the file directory input insert by the user */
		if(!CheckAutoSectionInput(m_edit_base_dir_name_cut_slave))
		{
			m_auto_slave_check_box_control.SetCheck(false);
			/* file directory is empty so we don't create the task*/
			return;
		}
		/* user input is valid so we initilized flags, Disable entries and create the thread*/
		m_automatic_slave_cut_flag = true;
		DisableAutoCutSlaveSection();
		/* 
    	   In order to avoid influence of reassign m_edit_cutSlaveTimeOffset each time UpdateData
	       is called, m_edit_autoSlaveTimeOffsetOnce is initilized only once according to user input
		   We initilize m_edit_autoSlaveTimeOffsetOnce only the check box is true - only when start test
		*/
		m_edit_autoSlaveTimeOffsetOnce = m_edit_cutSlaveTimeOffset;
		/* Create the thread that will operate the auto cut job*/
		hThread = CreateThread( 
			NULL,                        // no security attributes 
			0,                           // use default stack size  
			CutTab::ThreadCutFuncSlave,      // thread function 
			this,                        // argument to thread function 
			0,                           // use default creation flags 
			&dwThreadId);                // returns the thread identifier 
 
		// Check the return value for success. 
		if (hThread == NULL) 
		{
			MessageBox("Thread Execution failed!",NULL,MB_ICONHAND | MB_OK);
			return;
		}
		else 
		{
		  _getch();
		  CloseHandle( hThread );
		}
	}
	/* The check box is unchecked and we stop the cut task*/
	else
	{
		m_automatic_slave_cut_flag = false;
		EnableAutoCutSlaveSection();
	}
}
/*===========================================================================*/
void CutTab::OnCheckAutomaticDivide() 
{
    DWORD   dwThreadId, dwThrdParam = 1; 
    HANDLE  hThread; 

	/* Update tab data entries, and check the edit entry inputs inserted bty the user*/
	if(!UpdateData(TRUE))
	{
		m_auto_divide_check_box_control.SetCheck(false);
		return;
	}
	
	/* The check box is checked and we start the automatic cut thread*/
	if (m_btn_automatic_divide == TRUE)
	{
		/* checking the file directory input insert by the user */
		if( (!CheckAutoSectionInput(m_edit_base_dir_name_divide)) || (!CheckAutoSectionInput(m_edit_new_dir_name)) )
		{
			m_auto_divide_check_box_control.SetCheck(false);
			/* file directory is empty so we don't create the task*/
			return;
		}

		/* user input is valid so we initilized flags, Disable entries and create the thread*/
		m_automatic_divide_flag = true;
		DisableAutoDivideSection();
		/* 
		   In order to avoid influence of reassign m_edit_autoTimeOffset each time UpdateData
		   is called, m_edit_autoDivideTimeOffsetOnce is initilized only once according to user input
           We initilize m_edit_autoDivideTimeOffsetOnce only the check box is true - only when start test
		*/
		m_edit_autoDivideTimeOffsetOnce = m_edit_divideTimeOffset;

		/* Create the thread that will operate the auto cut job*/
		hThread = CreateThread( 
			NULL,                        // no security attributes 
			0,                           // use default stack size  
			CutTab::ThreadDivideFunc,      // thread function 
			this,                        // argument to thread function 
			0,                           // use default creation flags 
			&dwThreadId);                // returns the thread identifier 

		// Check the return value for success. 
		if (hThread == NULL) 
		{
			MessageBox("Thread Execution failed!",NULL,MB_ICONHAND | MB_OK);
			return;
		}
		else 
		{
		  _getch();
		  CloseHandle( hThread );
		}
	}
	/* The check box is unchecked and we stop the cut task*/
	else
	{
		m_automatic_divide_flag = false;
		EnableAutoDivideSection();
	}
}
/*===========================================================================*/

void CutTab::OnCheckAutomaticDivideSlave() 
{
    DWORD   dwThreadId, dwThrdParam = 1; 
    HANDLE  hThread; 

	/* Update tab data entries, and check the edit entry inputs inserted bty the user*/
	if(!UpdateData(TRUE))
	{
		m_auto_divide_slave_check_box_control.SetCheck(false);
		return;
	}
	
	/* The check box is checked and we start the automatic cut thread*/
	if (m_btn_automatic_divide_slave == TRUE)
	{
		/* checking the file directory input insert by the user */
		if( (!CheckAutoSectionInput(m_edit_base_dir_name_divide_slave)) || (!CheckAutoSectionInput(m_edit_new_dir_name_slave)) )
		{
			m_auto_divide_slave_check_box_control.SetCheck(false);
			/* file directory is empty so we don't create the task*/
			return;
		}

		/* user input is valid so we initilized flags, Disable entries and create the thread*/
		m_automatic_slave_divide_flag = true;
		DisableAutoDivideSlaveSection();
		/* 
		   In order to avoid influence of reassign m_edit_autoTimeOffset each time UpdateData
		   is called, m_edit_autoSlaveDivideTimeOffsetOnce is initilized only once according to user input
           We initilize m_edit_autoSlaveDivideTimeOffsetOnce only the check box is true - only when start test
		*/
		m_edit_autoSlaveDivideTimeOffsetOnce = m_edit_divideSlaveTimeOffset;

		/* Create the thread that will operate the auto cut job*/
		hThread = CreateThread( 
			NULL,                                // no security attributes 
			0,                                   // use default stack size  
			CutTab::ThreadDivideFuncSlave,      // thread function 
			this,                                // argument to thread function 
			0,                                   // use default creation flags 
			&dwThreadId);                        // returns the thread identifier 

		// Check the return value for success. 
		if (hThread == NULL) 
		{
			MessageBox("Thread Execution failed!",NULL,MB_ICONHAND | MB_OK);
			return;
		}
		else 
		{
		  _getch();
		  CloseHandle( hThread );
		}
	}
	/* The check box is unchecked and we stop the cut task*/
	else
	{
		m_automatic_slave_divide_flag = false;
		EnableAutoDivideSlaveSection();
	}
}

/*===========================================================================*/


DWORD CutTab::ThreadCutFunc( PVOID p ) 
{
	XUCHAR	  msg_data[MSG_LEN];
	int		  offset = 0, origin =0;
    CutTab   *pCutTab = (CutTab *)p;

	/* we keep in local variable the offset to add each cut request*/
	DWORD     initilizedCutSlice = pCutTab->m_edit_autoTimeOffsetOnce;
	
	/* adding the base time offset to the place to cut (only once)*/
	pCutTab->m_edit_autoTimeOffsetOnce += pCutTab->m_edit_baseCutTimeOffset;

    while(pCutTab->m_automatic_cut_flag)
	{
		/* at the begin of the loop the offset in msg_data buffer should always be 0 */
		offset = 0;
		
		/*sleep the time elapse according to user input*/
		Sleep(pCutTab->m_edit_elapse_btw_cut);

		/* offset for cut */
		ltoc(pCutTab->m_edit_autoTimeOffsetOnce, &msg_data[offset]);
		offset += 4;

		/* is cut from begin of file*/
		ltoc(origin, &msg_data[offset]);
		offset += 4;
        
		/* copy the dir name to msg_data buffer that should send to target*/
		memcpy(&msg_data[offset],pCutTab->m_edit_base_dir_name_cut.GetBuffer(50),50);

		/* Sending the cut request to Target*/
		int res = SendMessageToIRD(5, MSG_LEN, 13, 0, msg_data, 1);
		if(!msg_data[0] || res)
		{
            /* if the request fails at the target side we inform the user and return to initial state*/
			pCutTab->MessageBox("Execution failed at TARGET side!",NULL,MB_ICONHAND | MB_OK);
			pCutTab->m_auto_check_box_control.SetCheck(false);
			pCutTab->m_automatic_cut_flag = false;
			pCutTab->EnableAutoCutSection();
			return 0;
		}	
		/* add another slice of time offset to the next cut request*/
		pCutTab->m_edit_autoTimeOffsetOnce += initilizedCutSlice;
	}

	return 0;
}
/*-------------------------------------------------------------*/
DWORD CutTab::ThreadCutFuncSlave( PVOID p ) 
{
	XUCHAR	   msg_data[MSG_LEN];
	int		   offset = 0, origin =0;
    CutTab    *pCutTab = (CutTab *)p;

	/* we keep in local variable the offset to add each cut request*/
	DWORD      initilizedCutSlice = pCutTab->m_edit_autoSlaveTimeOffsetOnce;
	
	/* adding the base time offset to the place to cut (only once)*/
	pCutTab->m_edit_autoSlaveTimeOffsetOnce += pCutTab->m_edit_baseCutSlaveTimeOffset;

    while(pCutTab->m_automatic_slave_cut_flag)
	{
		/* at the begin of the loop the offset in msg_data buffer should always be 0 */
		offset = 0;

		/*sleep the time elapse according to user input*/
		Sleep(pCutTab->m_edit_elapse_btw_cut_slave);

		/* offset for cut */
		ltoc(pCutTab->m_edit_autoSlaveTimeOffsetOnce, &msg_data[offset]);
		offset += 4;


		/* is cut from begin of file*/
		ltoc(origin, &msg_data[offset]);
		offset += 4;

		/* copy the dir name to msg_data buffer that should send to target*/
		memcpy(&msg_data[offset],pCutTab->m_edit_base_dir_name_cut_slave.GetBuffer(50),50);

		/* Sending the cut request to Target*/
		int res = SendMessageToIRD(5, MSG_LEN, 13, 0, msg_data, 1);
		if(!msg_data[0] || res)
		{
            /* if the request fails at the target side we inform the user and return to initial state*/
			pCutTab->MessageBox("Execution failed at TARGET side!",NULL,MB_ICONHAND | MB_OK);
			pCutTab->m_auto_slave_check_box_control.SetCheck(false);
			pCutTab->m_automatic_slave_cut_flag = false;
			pCutTab->EnableAutoCutSlaveSection();
			return 0;
		}	
		/* add another slice of time offset to the next cut request*/
		pCutTab->m_edit_autoSlaveTimeOffsetOnce += initilizedCutSlice;
	}
	return 0;
}
/*===========================================================================*/

DWORD CutTab::ThreadDivideFunc( PVOID p ) 
{
	XUCHAR	        msg_data[MSG_LEN];
	int		        offset = 0, origin =0;
    CutTab         *pCutTab = (CutTab *)p;
	unsigned long   newDirNameSuffix = 1;
	CString         NewDirNameOrg = pCutTab->m_edit_new_dir_name;

	/* we keep in local variable the offset to add each cut request*/
	DWORD     initilizedCutSlice = pCutTab->m_edit_autoDivideTimeOffsetOnce;
	
	/* adding the base time offset to the place to cut (only once)*/
	pCutTab->m_edit_autoDivideTimeOffsetOnce += pCutTab->m_edit_baseDivideTimeOffset;

    while(pCutTab->m_automatic_divide_flag)
	{
		/* at the begin of the loop the offset in msg_data buffer should always be 0 */
		offset = 0;
		
		/*sleep the time elapse according to user input*/
		Sleep(pCutTab->m_edit_elapse_btw_divide);

		/* offset for cut */
		ltoc(pCutTab->m_edit_autoDivideTimeOffsetOnce, &msg_data[offset]);
		offset += 4;

		/* is cut from begin of file*/
		ltoc(origin, &msg_data[offset]);
		offset += 4;
        
		/* copy the dir name to msg_data buffer that should send to target*/
		memcpy(&msg_data[offset],pCutTab->m_edit_base_dir_name_divide.GetBuffer(50),50);
        offset += 50;

		/* Since the user insert the new dir name only once and we should create new dir name foreach msg to  target we add incremental suffix to the user new dir input*/
		pCutTab->m_edit_new_dir_name.Format(("%s%d"), NewDirNameOrg,newDirNameSuffix);
		
		/* copy to msg_data buffer the new directory name to create*/
	    memcpy(&msg_data[offset],pCutTab->m_edit_new_dir_name.GetBuffer(50),50);

		/* Sending the cut request to Target*/
		int res = SendMessageToIRD(5, MSG_LEN, 14, 0, msg_data, 1);
		if(!msg_data[0] || res)
		{
            /* if the request fails at the target side we inform the user and return to initial state*/
			pCutTab->MessageBox("Execution failed at TARGET side!",NULL,MB_ICONHAND | MB_OK);
			pCutTab->m_auto_divide_check_box_control.SetCheck(false);
			pCutTab->m_automatic_divide_flag = false;
			pCutTab->EnableAutoDivideSection();
			return 0;
		}	
		/* add another slice of time offset to the next cut request*/
		pCutTab->m_edit_autoDivideTimeOffsetOnce += initilizedCutSlice;
		/* increment dir name suffix so the next directory will have new name*/
		newDirNameSuffix++;
	}

	return 0;
}
/*===========================================================================*/

DWORD CutTab::ThreadDivideFuncSlave( PVOID p ) 
{
	XUCHAR	        msg_data[MSG_LEN];
	int		        offset = 0, origin =0;
    CutTab         *pCutTab = (CutTab *)p;
	unsigned long   newDirNameSuffix = 1;
	CString         NewDirNameOrg = pCutTab->m_edit_new_dir_name_slave;

	/* we keep in local variable the offset to add each cut request*/
	DWORD     initilizedCutSlice = pCutTab->m_edit_autoSlaveDivideTimeOffsetOnce;
	
	/* adding the base time offset to the place to cut (only once)*/
	pCutTab->m_edit_autoSlaveDivideTimeOffsetOnce += pCutTab->m_edit_baseDivideSlaveTimeOffset;

    while(pCutTab->m_automatic_slave_divide_flag)
	{
		/* at the begin of the loop the offset in msg_data buffer should always be 0 */
		offset = 0;
		
		/*sleep the time elapse according to user input*/
		Sleep(pCutTab->m_edit_elapse_btw_divide_slave);

		/* offset for cut */
		ltoc(pCutTab->m_edit_autoSlaveDivideTimeOffsetOnce, &msg_data[offset]);
		offset += 4;

		/* is cut from begin of file*/
		ltoc(origin, &msg_data[offset]);
		offset += 4;
        
		/* copy the dir name to msg_data buffer that should send to target*/
		memcpy(&msg_data[offset],pCutTab->m_edit_base_dir_name_divide_slave.GetBuffer(50),50);
        offset += 50;

		/* Since the user insert the new dir name only once and we should create new dir name foreach msg to  target we add incremental suffix to the user new dir input*/
		pCutTab->m_edit_new_dir_name_slave.Format(("%s%d"), NewDirNameOrg,newDirNameSuffix);
		
		/* copy to msg_data buffer the new directory name to create*/
	    memcpy(&msg_data[offset],pCutTab->m_edit_new_dir_name_slave.GetBuffer(50),50);

		/* Sending the cut request to Target*/
		int res = SendMessageToIRD(5, MSG_LEN, 14, 0, msg_data, 1);
		if(!msg_data[0] || res)
		{
            /* if the request fails at the target side we inform the user and return to initial state*/
			pCutTab->MessageBox("Execution failed at TARGET side!",NULL,MB_ICONHAND | MB_OK);
			pCutTab->m_auto_divide_slave_check_box_control.SetCheck(false);
			pCutTab->m_automatic_slave_divide_flag = false;
			pCutTab->EnableAutoDivideSlaveSection();
			return 0;
		}	
		/* add another slice of time offset to the next cut request*/
		pCutTab->m_edit_autoSlaveDivideTimeOffsetOnce += initilizedCutSlice;
		/* increment dir name suffix so the next directory will have new name*/
		newDirNameSuffix++;
	}

	return 0;
}

/*-------------------------------------------------------------*/
bool CutTab::CheckAutoSectionInput(CString str)
{
	if(str.IsEmpty())
	{
		MessageBox("Dir Name is empty!",NULL,MB_ICONHAND | MB_OK);
		return false;
	}
	else
	{
		return true;
	}
}

/*-------------------------------------------------------------*/
void CutTab::OnResetButton() 
{
	XUCHAR	  msg_data[MSG_LEN];
	int		  offset = 0, origin =0;

	/* Update tab data entries, and check the edit entry inputs inserted bty the user*/
	if(!UpdateData(TRUE))
		return;

	/* checking the file directory input insert by the user */
	if(!CheckAutoSectionInput(m_edit_base_dir_name_time_base))
	{
		return;
	}

	/* copy to msg_data buffer the base directory name*/
	memcpy(&msg_data[offset],m_edit_base_dir_name_time_base.GetBuffer(50),50);

	/* Sending the cut request to Target*/
	int res = SendMessageToIRD(5, MSG_LEN, 15, 0, msg_data, 1);
	if(!msg_data[0] || res)
	{
       /* if the request fails at the target side we inform the user and return*/
		MessageBox("Execution failed At Target!",NULL,MB_ICONHAND | MB_OK);
		return;
	}	
}

/*-------------------------------------------------------------*/
void CutTab::OnDurationButton() 
{
	XUCHAR	   msg_data[MSG_LEN];
	int		   offset = 0, origin =0;

	/* Update tab data entries, and check the edit entry inputs inserted by the user*/
	if(!UpdateData(TRUE))
		return;

	/* checking the file directory input insert by the user */
	if(!CheckAutoSectionInput(m_edit_base_dir_name_duration))
	{
		return;
	}

	/* copy to msg_data buffer the base directory name*/
	memcpy(&msg_data[offset],m_edit_base_dir_name_duration.GetBuffer(50),50);

	/* Sending the cut request to Target*/
	int res = SendMessageToIRD(5, MSG_LEN, 16, 0, msg_data, 1);
	if(!msg_data[0] || res)
	{
       /* if the request fails at the target side we inform the user and return*/
		MessageBox("Execution failed At Target!",NULL,MB_ICONHAND | MB_OK);
		return;
	}	
}
/*-------------------------------------------------------------*/
void CutTab::DisableAutoCutSection()
{
	GetDlgItem(IDC_EDIT_OFFSET)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_BASE_DIR_NAME_CUT)->EnableWindow(FALSE);
	GetDlgItem(IDC_ELAPSE_BETWEEN_CUT)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_BASE_OFFSET_CUT)->EnableWindow(FALSE);
	GetDlgItem(IDC_CUT_BUTTON)->EnableWindow(FALSE);
	
}
/*-------------------------------------------------------------*/

void CutTab::EnableAutoCutSection()
{
	GetDlgItem(IDC_EDIT_OFFSET)->EnableWindow(true);
	GetDlgItem(IDC_EDIT_BASE_DIR_NAME_CUT)->EnableWindow(true);
	GetDlgItem(IDC_ELAPSE_BETWEEN_CUT)->EnableWindow(true);
	GetDlgItem(IDC_EDIT_BASE_OFFSET_CUT)->EnableWindow(true);
	GetDlgItem(IDC_CUT_BUTTON)->EnableWindow(true);
}
/*-------------------------------------------------------------*/
void CutTab::DisableAutoCutSlaveSection()
{
	GetDlgItem(IDC_EDIT_OFFSET_SLAVE)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_BASE_DIR_NAME_CUT_SLAVE)->EnableWindow(FALSE);
	GetDlgItem(IDC_ELAPSE_BETWEEN_CUT_SLAVE)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_BASE_OFFSET_CUT_SLAVE)->EnableWindow(FALSE);
	GetDlgItem(IDC_CUT_BUTTON_SLAVE)->EnableWindow(FALSE);
}
/*-------------------------------------------------------------*/
void CutTab::EnableAutoCutSlaveSection()
{
	GetDlgItem(IDC_EDIT_OFFSET_SLAVE)->EnableWindow(true);
	GetDlgItem(IDC_EDIT_BASE_DIR_NAME_CUT_SLAVE)->EnableWindow(true);
	GetDlgItem(IDC_ELAPSE_BETWEEN_CUT_SLAVE)->EnableWindow(true);
	GetDlgItem(IDC_EDIT_BASE_OFFSET_CUT_SLAVE)->EnableWindow(true);
	GetDlgItem(IDC_CUT_BUTTON_SLAVE)->EnableWindow(true);
}
/*-------------------------------------------------------------*/

void CutTab::DisableAutoDivideSection()
{
	GetDlgItem(IDC_EDIT_BASE_OFFSET_DIVIDE)->EnableWindow(FALSE);
	GetDlgItem(IDC_ELAPSE_BETWEEN_DIVIDE)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_OFFSET_DIVIDE)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_BASE_DIR_NAME_DIVIDE)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_NEW_DIR_NAME_DIVIDE)->EnableWindow(FALSE);
	GetDlgItem(IDC_DIVIDE_BUTTON)->EnableWindow(FALSE);
}
/*-------------------------------------------------------------*/
void CutTab::EnableAutoDivideSection()
{
	GetDlgItem(IDC_EDIT_BASE_OFFSET_DIVIDE)->EnableWindow(true);
	GetDlgItem(IDC_ELAPSE_BETWEEN_DIVIDE)->EnableWindow(true);
	GetDlgItem(IDC_EDIT_OFFSET_DIVIDE)->EnableWindow(true);
	GetDlgItem(IDC_EDIT_BASE_DIR_NAME_DIVIDE)->EnableWindow(true);
	GetDlgItem(IDC_EDIT_NEW_DIR_NAME_DIVIDE)->EnableWindow(true);
	GetDlgItem(IDC_DIVIDE_BUTTON)->EnableWindow(true);
}
/*-------------------------------------------------------------*/
void CutTab::DisableAutoDivideSlaveSection()
{
	GetDlgItem(IDC_EDIT_BASE_OFFSET_DIVIDE_SLAVE)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_OFFSET_DIVIDE_SLAVE)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_BASE_DIR_NAME_DIVIDE_SLAVE)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_NEW_DIR_NAME_DIVIDE_SLAVE)->EnableWindow(FALSE);
	GetDlgItem(IDC_ELAPSE_BETWEEN_DIVIDE_SLAVE)->EnableWindow(FALSE);
	GetDlgItem(IDC_DIVIDE_BUTTON_SLAVE)->EnableWindow(FALSE);
}
/*-------------------------------------------------------------*/
void CutTab::EnableAutoDivideSlaveSection()
{
	GetDlgItem(IDC_EDIT_BASE_OFFSET_DIVIDE_SLAVE)->EnableWindow(true);
    GetDlgItem(IDC_EDIT_OFFSET_DIVIDE_SLAVE)->EnableWindow(true);
	GetDlgItem(IDC_EDIT_BASE_DIR_NAME_DIVIDE_SLAVE)->EnableWindow(true);
	GetDlgItem(IDC_EDIT_NEW_DIR_NAME_DIVIDE_SLAVE)->EnableWindow(true);
	GetDlgItem(IDC_ELAPSE_BETWEEN_DIVIDE_SLAVE)->EnableWindow(true);
	GetDlgItem(IDC_DIVIDE_BUTTON_SLAVE)->EnableWindow(true);
}


