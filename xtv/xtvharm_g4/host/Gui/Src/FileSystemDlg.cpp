// FileSystemDlg.cpp : implementation file
//

#include "stdafx.h"
//#include <Winuser.h>
#include "Harmonizer.h"
#include "FileSystemDlg.h"
#include "FSTestsPCWrapper.h"

#define FS_TIME_OUT		15000
static HWND hWnd;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// My callback procedure that writes the rich edit control contents
// to a file.
static DWORD CALLBACK 
MyStreamInCallback(DWORD dwCookie, LPBYTE pbBuff, LONG cb, LONG *pcb)
{
   CFile* pFile = (CFile*) dwCookie;

   *pcb = pFile->Read(pbBuff, cb);

   return 0;
}

/////////////////////////////////////////////////////////////////////////////
// CFileSystemDlg property page

IMPLEMENT_DYNCREATE(CFileSystemDlg, CPropertyPage)

CFileSystemDlg::CFileSystemDlg() : CPropertyPage(CFileSystemDlg::IDD)
{
	//{{AFX_DATA_INIT(CFileSystemDlg)
	m_cmb_api_str = _T("");
	m_chk_synchronize = FALSE;
	//}}AFX_DATA_INIT
	GetCurrentDirectory(
  300,  // size of directory buffer
  (LPTSTR)app_path       // directory buffer
);
}

CFileSystemDlg::~CFileSystemDlg()
{
}

void CFileSystemDlg::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CFileSystemDlg)
	DDX_Control(pDX, IDC_REDIT_FS_DESC, m_redit_fs_desc);
	DDX_Control(pDX, IDC_STAT_PARA6, m_stat_para6);
	DDX_Control(pDX, IDC_STAT_PARA5, m_stat_para5);
	DDX_Control(pDX, IDC_STAT_PARA4, m_stat_para4);
	DDX_Control(pDX, IDC_STAT_PARA3, m_stat_para3);
	DDX_Control(pDX, IDC_STAT_PARA2, m_stat_para2);
	DDX_Control(pDX, IDC_STAT_PARA1, m_stat_para1);
	DDX_Control(pDX, IDC_EDIT_PARA5, m_edit_para5);
	DDX_Control(pDX, IDC_EDIT_PARA6, m_edit_para6);
	DDX_Control(pDX, IDC_EDIT_PARA4, m_edit_para4);
	DDX_Control(pDX, IDC_EDIT_PARA3, m_edit_para3);
	DDX_Control(pDX, IDC_EDIT_PARA2, m_edit_para2);
	DDX_Control(pDX, IDC_EDIT_PARA1, m_edit_para1);
	DDX_Control(pDX, IDC_BTN_PERFORM, m_btn_perform);
	DDX_Control(pDX, IDC_CMB_API, m_cmb_api_ctrl);
	DDX_CBString(pDX, IDC_CMB_API, m_cmb_api_str);
	DDX_Check(pDX, IDC_CHK_SYNCHRONIZE, m_chk_synchronize);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CFileSystemDlg, CPropertyPage)
	//{{AFX_MSG_MAP(CFileSystemDlg)
	ON_CBN_EDITCHANGE(IDC_CMB_API, OnEditchangeCmbApi)
	ON_CBN_SELCHANGE(IDC_CMB_API, OnSelchangeCmbApi)
	ON_BN_CLICKED(IDC_BTN_PERFORM, OnBtnPerform)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CFileSystemDlg message handlers

BOOL CFileSystemDlg::OnInitDialog() 
{
	CPropertyPage::OnInitDialog();
//	m_redit_fs_desc.SetBackgroundColor(FALSE,RGB(192, 192, 192));//0xc0c0c0);
	m_redit_fs_desc.SetBackgroundColor(FALSE,GetSysColor(COLOR_3DFACE));

	m_btn_perform.SetButtonStyle(BS_DEFPUSHBUTTON);
	hWnd=this->GetSafeHwnd();

#ifdef GUI_POWER_STATE_SUPPORT
	m_cmb_api_ctrl.InsertString(-1,"AttachPowerObserver");
	m_cmb_api_ctrl.InsertString(-1,"SetPowerState");
	m_cmb_api_ctrl.InsertString(-1,"GetPowerState");
	m_cmb_api_ctrl.InsertString(-1,"GetAvailablePowerStates");
	m_cmb_api_ctrl.InsertString(-1,"PowerReady");
	m_cmb_api_ctrl.InsertString(-1,"PowerStateScript");
#endif /* GUI_POWER_STATE_SUPPORT */

	m_cmb_api_ctrl.InsertString(-1,"CutMultiTask");

#ifdef PHASE_3_1
	m_cmb_api_ctrl.InsertString(-1,"Phase 3.1 hard coded");
	m_cmb_api_ctrl.InsertString(-1,"Set_Preorder_size");
	m_cmb_api_ctrl.InsertString(-1,"Get_Preorder_size");
	m_cmb_api_ctrl.InsertString(-1,"GetMaxOpenedStreams");
	m_cmb_api_ctrl.InsertString(-1,"CompareExtFileWithFAT");
	m_cmb_api_ctrl.InsertString(-1,"CheckFreeSpaceListVsFAT");
#endif /*PHASE_3_1*/

	m_cmb_api_ctrl.InsertString(-1,"XHddLowInit");
	m_cmb_api_ctrl.InsertString(-1,"XHddLowOpen");
	m_cmb_api_ctrl.InsertString(-1,"XHddLowClose");
	m_cmb_api_ctrl.InsertString(-1,"XHddLowGetMaxDrvCnt");
	m_cmb_api_ctrl.InsertString(-1,"XHddLowRead");
	m_cmb_api_ctrl.InsertString(-1,"XHddLowWrite");
	m_cmb_api_ctrl.InsertString(-1,"XHddLowFlush");
	m_cmb_api_ctrl.InsertString(-1,"XHddLowGetSerialNum");
	m_cmb_api_ctrl.InsertString(-1,"XHddLowGetStatus");
	m_cmb_api_ctrl.InsertString(-1,"XHddLowChkMediaChng");
	m_cmb_api_ctrl.InsertString(-1,"XHddLowAbort");
	m_cmb_api_ctrl.InsertString(-1,"XHddLowDMARead");
	m_cmb_api_ctrl.InsertString(-1,"XHddLowDMAWrite");

	// Health tests handling !
	m_cmb_api_ctrl.InsertString(-1,"HDDTests GetSupportTests");
	m_cmb_api_ctrl.InsertString(-1,"HDDTests ShortTest");
	m_cmb_api_ctrl.InsertString(-1,"HDDTests ExtendedTest");
	m_cmb_api_ctrl.InsertString(-1,"HDDTests SelectiveTest");
	m_cmb_api_ctrl.InsertString(-1,"HDDTests LowLevelFormat");
	m_cmb_api_ctrl.InsertString(-1,"HDDTests GetSupportInfo");
	m_cmb_api_ctrl.InsertString(-1,"HDDTests GetSMART");
	m_cmb_api_ctrl.InsertString(-1,"HDDTests GetTemperature");
	m_cmb_api_ctrl.InsertString(-1,"HDDTests GetDiskID");
	m_cmb_api_ctrl.InsertString(-1,"HDDTests AbortTest");


	// Handling Bad-Sector and ATA Raw command !
	m_cmb_api_ctrl.InsertString(-1,"Bad Sector in File");
	m_cmb_api_ctrl.InsertString(-1,"Bad Sector in LBA");
	m_cmb_api_ctrl.InsertString(-1,"Bad Sector in Region");

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CFileSystemDlg::OnEditchangeCmbApi() 
{
	// TODO: Add your control notification handler code here
	m_cmb_api_ctrl.SetEditSel(0, -1);
	m_cmb_api_ctrl.Clear();
	m_btn_perform.EnableWindow(FALSE);

	m_stat_para1.ShowWindow(SW_HIDE);
	m_stat_para2.ShowWindow(SW_HIDE);
	m_stat_para3.ShowWindow(SW_HIDE);
	m_stat_para4.ShowWindow(SW_HIDE);
	m_stat_para5.ShowWindow(SW_HIDE);
	m_stat_para6.ShowWindow(SW_HIDE);
	m_edit_para1.ShowWindow(SW_HIDE);
	m_edit_para2.ShowWindow(SW_HIDE);
	m_edit_para3.ShowWindow(SW_HIDE);
	m_edit_para4.ShowWindow(SW_HIDE);
	m_edit_para5.ShowWindow(SW_HIDE);
	m_edit_para6.ShowWindow(SW_HIDE);

}

void CFileSystemDlg::OnSelchangeCmbApi() 
{
	// TODO: Add your control notification handler code here
	CString Str;
	
	EDITSTREAM es;
	char tmp_desc_path[300];
	
	es.pfnCallback = MyStreamInCallback; 
	

	m_btn_perform.EnableWindow();
	m_btn_perform.SetFocus();
	m_btn_perform.SetButtonStyle(BS_DEFPUSHBUTTON);


	m_cmb_api_ctrl.GetLBText(m_cmb_api_ctrl.GetCurSel(),Str);

	if(Str=="Format Disk")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descFormat.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Style Disk")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descStyle.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Disk Style (1/2):");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Make Directory")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descMkdir.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Directory Name:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Make File")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descCreate.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("DATA=1 MPEG=2:");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Seek File")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descSeek.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Offset(hex!):");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Origin:");
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Write File")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descWrite.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Unit Size:");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Units Number:");
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Read File")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descRead.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Number Of Bytes:");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Number Of Reads:");
		m_stat_para4.ShowWindow(SW_SHOW);
		m_stat_para4.SetWindowText("Compare:");
	//	m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_SHOW);
		//m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Close File")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descClose.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Remove Directory")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descRmdir.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Directory Name:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Delete File")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descDelfile.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Rename File")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descRename.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Old File Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("New File Name:");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Set Directory")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descSetdir.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Directory Name:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Hard Code Script")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descScript.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("DATA=1 MPEG=2:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Step Number:");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Get The Tree")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descTree.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Root Directory:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Include Subdirectories:");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Fill Disk by Size")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descFill.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("How Many Times:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Size (GB) to fill :");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Fill Disk by Percentage")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descFil_by_percentl.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("% of Disk to fill (1-100):");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Flush")
	{
		m_redit_fs_desc.SetWindowText("");
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Handle:");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Open File")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descOpen.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Mode:");
	//	m_stat_para3.ShowWindow(SW_SHOW);
	//	m_stat_para3.SetWindowText("Mode:");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
	//	m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Create Many Files")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descCreatefiles.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Number Of Files:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("DATA=1 MPEG=2:");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Close Files:");
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Invalid Handle")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descInvhan.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Action Type:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Handle:");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Get First Directory File")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descGfirst.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Get Next Directory File")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descGnext.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Get Directory Done")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descGdone.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Multi Threads Scenarios")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descMultithread.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Step Number:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Is The File Is A Dir")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descIsdir.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="File Status")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descStat.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Get Free LBA")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descFreelba.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Number Of Blocks(hex!):");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Get Allocated LBA")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descAllocatedlba.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Offset(hex!):");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Number Of Blocks(hex!):");
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Allocation Test")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descLbatest.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Number Of Allocations:");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Size Of Block(hex!):");
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="MPEG Stream Write")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descRecord.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Block Size:");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Sleep Time:");
		m_stat_para4.ShowWindow(SW_SHOW);
		m_stat_para4.SetWindowText("Number Of Writes:");
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_SHOW);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="MPEG Stream Read")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descPlay.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Offset:(hex!)");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Block Size:");
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Scan Stream")
	{
		m_redit_fs_desc.SetWindowText("");
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Disk Information")
	{
		m_redit_fs_desc.SetWindowText("");
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Number:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Pc Read")
	{
	//	CFile cFile("DescriptionFolder\\descGnext.rtf", CFile::modeRead);
	//	es.dwCookie = (DWORD) &cFile;
	//	m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_redit_fs_desc.SetWindowText("");		// Clear test if no file exist

		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Auto Data To Stream")
	{
	//	CFile cFile("DescriptionFolder\\descGnext.rtf", CFile::modeRead);
	//	es.dwCookie = (DWORD) &cFile;
	//	m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_redit_fs_desc.SetWindowText("");		// Clear test if no file exist

		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Get Last Error")
	{
	//	CFile cFile("DescriptionFolder\\descGnext.rtf", CFile::modeRead);
	//	es.dwCookie = (DWORD) &cFile;
	//	m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_redit_fs_desc.SetWindowText("");		// Clear test if no file exist

		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Divide File")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descDivideFile.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Chopping Size:");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Chopped File Name:");
		m_stat_para4.ShowWindow(SW_SHOW);
		m_stat_para4.SetWindowText("File Type:");
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_SHOW);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="CutMultiTask")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descCutMultiTask.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Action (Hex):");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("File cut mode1:");
		m_stat_para4.ShowWindow(SW_SHOW);
		m_stat_para4.SetWindowText("Size to cut:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Destination mode2:");
		m_stat_para6.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_SHOW);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
#ifdef PHASE_3_1
	else if(Str=="Phase 3.1 hard coded")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descPhase_3_1_tests.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Action:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Set_Preorder_size")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descSet_Preorder_size.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("size:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="Get_Preorder_size")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descGet_Preorder_size.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="GetMaxOpenedStreams")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descGetMaxOpenedStreams.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="CompareExtFileWithFAT")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descCompareExtFileWithFAT.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File name:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="CheckFreeSpaceListVsFAT")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descCheckFreeSpaceListVsFAT.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
#endif /*PHASE_3_1*/
#ifdef GUI_POWER_STATE_SUPPORT
	else if(Str=="AttachPowerObserver")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descPowerObserver.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="SetPowerState")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descSetPowerState.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Power State:");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="GetPowerState")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descGetPowerState.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Name:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="GetAvailablePowerStates")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descGetAvailablePowerStates.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Name:");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="PowerReady")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descPowerReady.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Power State:");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="PowerStateScript")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descPowerStateScript.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Name:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Delay:");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Script String(Hex!):");
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_SHOW);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	
#endif /* GUI_POWER_STATE_SUPPORT */

	else if(Str=="XHddLowInit")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descXHddLowInit.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	

	else if(Str=="XHddLowOpen")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descXHddLowOpen.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Num :");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	

	else if(Str=="XHddLowClose")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descXHddLowClose.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Num :");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	

	else if(Str=="XHddLowGetMaxDrvCnt")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descXHddLowGetMaxDrvCnt.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	

	else if(Str=="XHddLowRead")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descXHddLowRead.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Num :");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("LBA :");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Num of Sectors :");
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	

	else if(Str=="XHddLowWrite")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descXHddLowWrite.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Num :");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("LBA :");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Num of Sectors :");
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);

	}	

	else if(Str=="XHddLowFlush")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descXHddLowFlush.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Num :");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	

	else if(Str=="XHddLowGetSerialNum")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descXHddLowGetSerialNum.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Num :");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	

	else if(Str=="XHddLowGetStatus")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descXHddLowGetStatus.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Num :");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	

	else if(Str=="XHddLowChkMediaChng")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descXHddLowChkMediaChng.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Num :");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	
	else if(Str=="XHddLowAbort")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descXHddLowAbort.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	
	else if(Str=="XHddLowDMARead")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descXHddLowDMARead.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Num :");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("LBA :");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Num of Sectors :");
		m_stat_para4.ShowWindow(SW_SHOW);
		m_stat_para4.SetWindowText("Check Error Flag :");
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_SHOW);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	
	else if(Str=="XHddLowDMAWrite")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descXHddLowDMAWrite.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Drive Num :");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("LBA :");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Num of Sectors :");
		m_stat_para4.ShowWindow(SW_SHOW);
		m_stat_para4.SetWindowText("Check Error Flag :");
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_SHOW);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	
	}	

	else if(Str=="HDDTests GetSupportTests")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descGetSupportTests.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="HDDTests ShortTest")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descHDDTestsShortTest.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("synchronize:");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	
	else if(Str=="HDDTests ExtendedTest")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descHDDTestsExtendedTest.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("synchronize:");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	
	else if(Str=="HDDTests SelectiveTest")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descHDDTestsSelectiveTest.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Number of LBA Regions:");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("synchronize:");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Selection List:");
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_SHOW);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	

	else if(Str=="HDDTests LowLevelFormat")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descHDDTestsLowLevelFormat.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}
	else if(Str=="HDDTests GetSupportInfo")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descHDDTestsGetSupportInfo.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	
	else if(Str=="HDDTests GetSMART")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descHDDTestsGetSMART.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	
	else if(Str=="HDDTests GetTemperature")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descHDDTestsGetTemperature.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	
	else if(Str=="HDDTests GetDiskID")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descHDDTestsGetDiskID.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	
	else if(Str=="HDDTests AbortTest")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descHDDTestsAbortTest.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_HIDE);
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_HIDE);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	}	

	// Handling the blocks of Bad-Sector and ATA Raw command.
	else if(Str=="Bad Sector in File")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descBadSectorInFile.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("File Name :");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("First sector offset :");
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para3.SetWindowText("Total num of sectors :");
		m_stat_para4.ShowWindow(SW_SHOW);
		m_stat_para4.SetWindowText("Every x sectors :");
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_SHOW);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	
	}

	else if(Str=="Bad Sector in LBA")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descBadSectorinLBA.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("LBA num :");
		m_stat_para2.ShowWindow(SW_HIDE);
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_HIDE);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	
	}

	else if(Str=="Bad Sector in Region")
	{
		sprintf(tmp_desc_path,"%s\\DescriptionFolder\\descBadSectorinRegion.rtf",app_path);
		CFile cFile(tmp_desc_path, CFile::modeRead);
		es.dwCookie = (DWORD) &cFile;
		m_redit_fs_desc.StreamIn(SF_RTF, es);
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para1.SetWindowText("Area Region :");
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para2.SetWindowText("Region Sector offset :");
		m_stat_para3.ShowWindow(SW_HIDE);
		m_stat_para4.ShowWindow(SW_HIDE);
		m_stat_para5.ShowWindow(SW_HIDE);
		m_stat_para6.ShowWindow(SW_HIDE);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_HIDE);
		m_edit_para4.ShowWindow(SW_HIDE);	
		m_edit_para5.ShowWindow(SW_HIDE);
		m_edit_para6.ShowWindow(SW_HIDE);
	
	}

	else
	{
		m_redit_fs_desc.SetWindowText("");
		m_stat_para1.ShowWindow(SW_SHOW);
		m_stat_para2.ShowWindow(SW_SHOW);
		m_stat_para3.ShowWindow(SW_SHOW);
		m_stat_para4.ShowWindow(SW_SHOW);
		m_stat_para5.ShowWindow(SW_SHOW);
		m_stat_para6.ShowWindow(SW_SHOW);
		m_edit_para1.ShowWindow(SW_SHOW);
		m_edit_para2.ShowWindow(SW_SHOW);
		m_edit_para3.ShowWindow(SW_SHOW);
		m_edit_para4.ShowWindow(SW_SHOW);
		m_edit_para5.ShowWindow(SW_SHOW);
		m_edit_para6.ShowWindow(SW_SHOW);
	}
}

void CFileSystemDlg::OnBtnPerform() 
{
	// TODO: Add your control notification handler code here
	char Str[MSG_LEN],Str1[MSG_LEN];
	memset(Str,0,MSG_LEN);
	memset(Str1,0,MSG_LEN);
	int integer1,i,j,size,isize;
	CString cstr;
	UpdateData();
	if(m_cmb_api_str=="Format Disk")
	{
		if(SendMessageToIRDWrapper(1,0,1,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Style Disk")
	{
		m_edit_para1.GetWindowText(Str,10);
		Str[0]=atoi(Str);
		if(SendMessageToIRDWrapper(1,1,2,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Make Directory")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,MSG_LEN);
		integer1=strlen(Str);
		
		if(SendMessageToIRDWrapper(1,integer1+1,3,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Make File")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,50);

		m_edit_para2.GetWindowText(Str1,5);
		Str[50]=atoi(Str1);

		if(SendMessageToIRDWrapper(1,55,4,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Seek File")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,50);

		integer1=m_edit_para2.GetWindowText(Str1,16+1);
		for(i=50;i<50+(16-integer1);i++)
			Str[i]='0';
		j=i;
		for(;i<50+16;i++)
			Str[i]=Str1[i-j];
		m_edit_para3.GetWindowText(&Str[70],10);
		//Str[70]=atoi(Str1);

		if(SendMessageToIRDWrapper(1,75,5,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Write File")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,50);

		m_edit_para2.GetWindowText(&Str[50],15+1);
		//for(i=0;i<15;i++)
		//	Str[50+i]=Str1[i];
		m_edit_para3.GetWindowText(&Str[65],15+1);
		//for(i=0;i<15;i++)
		//	Str[65+i]=Str1[i];

		if(SendMessageToIRDWrapper(1,80,6,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Read File")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,50);

		m_edit_para2.GetWindowText(&Str[50],15+1);
		m_edit_para3.GetWindowText(&Str[65],15+1);
		//for(i=0;i<15;i++)
		//	Str[50+i]=Str1[i];
		m_edit_para4.GetWindowText(&Str[80],15+1);
		//Str[65]=atoi(Str1);

		if(SendMessageToIRDWrapper(1,95,7,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Close File")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,MSG_LEN);
		integer1=strlen(Str);
		
		if(SendMessageToIRDWrapper(1,integer1+1,8,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Remove Directory")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,MSG_LEN);
		integer1=strlen(Str);

		if(SendMessageToIRDWrapper(1,integer1+1,9,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Delete File")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,MSG_LEN);
		integer1=strlen(Str);

		if(SendMessageToIRDWrapper(1,integer1+1,10,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Rename File")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,50);

		m_edit_para2.GetWindowText(&Str[50],50);
		//for(i=0;i<50;i++)
		//	Str[50+i]=Str1[i];
		
		if(SendMessageToIRDWrapper(1,100,11,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Set Directory")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,MSG_LEN);
		integer1=strlen(Str);

		if(SendMessageToIRDWrapper(1,integer1+1,12,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Hard Code Script")
	{
		m_edit_para1.GetWindowText(Str,10);
		//Str[0]=atoi(Str);
		m_edit_para2.GetWindowText(&Str[5],10);
		//Str[5]=atoi(Str1);
		if(SendMessageToIRDWrapper(1,10,13,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Get The Tree")
	{
		m_edit_para1.GetWindowText(Str,50);
		m_edit_para2.GetWindowText(&Str[50],5);
		//Str[50]=atoi(Str1);

		if(SendMessageToIRDWrapper(1,55,14,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Fill Disk by Size")
	{
		m_edit_para1.GetWindowText(Str,50);
		m_edit_para2.GetWindowText(&Str[50],5);

		if(SendMessageToIRDWrapper(1,55,15,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Fill Disk by Percentage")
	{
		m_edit_para1.GetWindowText(Str,5);

		if(SendMessageToIRDWrapper(1,5,63,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Flush")
	{
		m_edit_para1.GetWindowText(Str,50);
		m_edit_para2.GetWindowText(&Str[50],50);
		//for(i=0;i<50;i++)
		//	Str[50+i]=Str1[i];
		
		if(SendMessageToIRDWrapper(1,100,16,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Open File")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,50);

		m_edit_para2.GetWindowText(&Str[50],15);
		//for(i=0;i<15;i++)
		//	Str[50+i]=Str1[i];
	//	m_edit_para3.GetWindowText(&Str[65],15);
		//for(i=0;i<15;i++)
		//	Str[65+i]=Str1[i];

		if(SendMessageToIRDWrapper(1,80,17,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Create Many Files")
	{
		m_edit_para1.GetWindowText(Str,10);
		m_edit_para2.GetWindowText(&Str[10],10);
		//for(i=0;i<10;i++)
		//	Str[10+i]=Str1[i];
		m_edit_para3.GetWindowText(&Str[20],10);
		//for(i=0;i<10;i++)
		//	Str[20+i]=Str1[i];

		if(SendMessageToIRDWrapper(1,30,18,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Invalid Handle")
	{
		m_edit_para1.GetWindowText(Str,10);
		if(m_edit_para2.GetWindowTextLength()==0)
			itoa(65000,&Str[10],10);
		else
			m_edit_para2.GetWindowText(&Str[10],10);
		if(SendMessageToIRDWrapper(1,20,19,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Get First Directory File")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,MSG_LEN);
		integer1=strlen(Str);

		if(SendMessageToIRDWrapper(1,integer1+1,20,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Get Next Directory File")
	{
		if(SendMessageToIRDWrapper(1,0,21,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Get Directory Done")
	{
		if(SendMessageToIRDWrapper(1,0,22,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Multi Threads Scenarios")
	{
		m_edit_para1.GetWindowText(Str,10);
		//Str[0]=atoi(Str);
		if(SendMessageToIRDWrapper(1,1,23,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Is The File Is A Dir")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,MSG_LEN);
		integer1=strlen(Str);

		if(SendMessageToIRDWrapper(1,integer1+1,24,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="File Status")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,MSG_LEN);
		integer1=strlen(Str);

		if(SendMessageToIRDWrapper(1,integer1+1,25,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Get Free LBA")
	{
		m_edit_para1.GetWindowText(Str,50);
		integer1=m_edit_para2.GetWindowText(Str1,16+1);
		for(i=50;i<50+(16-integer1);i++)
			Str[i]='0';
		j=i;
		for(;i<50+16;i++)
			Str[i]=Str1[i-j];

		if(SendMessageToIRDWrapper(1,70,26,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Get Allocated LBA")
	{
		m_edit_para1.GetWindowText(Str,50);
		integer1=m_edit_para2.GetWindowText(Str1,16+1);
		for(i=50;i<50+(16-integer1);i++)
			Str[i]='0';
		j=i;
		for(;i<50+16;i++)
			Str[i]=Str1[i-j];
		integer1=m_edit_para3.GetWindowText(Str1,16+1);
		for(i=70;i<70+(16-integer1);i++)
			Str[i]='0';
		j=i;
		for(;i<70+16;i++)
			Str[i]=Str1[i-j];

		if(SendMessageToIRDWrapper(1,90,27,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Allocation Test")
	{
		m_edit_para1.GetWindowText(Str,50);
		m_edit_para2.GetWindowText(&Str[50],15);
		//for(i=0;i<15;i++)
		//	Str[50+i]=Str1[i];
		integer1=m_edit_para3.GetWindowText(Str1,16+1);
		for(i=70;i<70+(16-integer1);i++)
			Str[i]='0';
		j=i;
		for(;i<70+16;i++)
			Str[i]=Str1[i-j];

		if(SendMessageToIRDWrapper(1,90,28,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="MPEG Stream Write")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,50);

		m_edit_para2.GetWindowText(&Str[50],20);
		//for(i=0;i<20;i++)
		//	Str[50+i]=Str1[i];
		m_edit_para3.GetWindowText(&Str[70],20);
		//for(i=0;i<20;i++)
		//	Str[70+i]=Str1[i];
		m_edit_para4.GetWindowText(&Str[90],20);
		//for(i=0;i<20;i++)
		//	Str[90+i]=Str1[i];
		

		if(SendMessageToIRDWrapper(1,110,29,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="MPEG Stream Read")
	{
		m_edit_para1.GetWindowText(Str,50);
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,50);

		integer1=m_edit_para2.GetWindowText(Str1,16+1);
		for(i=50;i<50+(16-integer1);i++)
			Str[i]='0';
		j=i;
		for(;i<50+16;i++)
			Str[i]=Str1[i-j];
		m_edit_para3.GetWindowText(&Str[70],15);
		//for(i=0;i<15;i++)
		//	Str[70+i]=Str1[i];

		if(SendMessageToIRDWrapper(1,90,30,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Scan Stream")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,MSG_LEN);
		integer1=strlen(Str);

		if(SendMessageToIRDWrapper(1,integer1+1,31,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Disk Information")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,50);
		integer1=strlen(Str);

		if(SendMessageToIRDWrapper(1,10,32,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Pc Read")
	{
		if(SendMessageToIRDWrapper(1,0,33,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Auto Data To Stream")
	{
		if(SendMessageToIRDWrapper(1,0,34,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Get Last Error")
	{
		if(SendMessageToIRDWrapper(1,0,35,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Divide File")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,50);

		m_edit_para2.GetWindowText(&Str[50],20);
		m_edit_para4.GetWindowText(&Str[70],2);
		m_edit_para3.GetWindowText(&Str[72],48);
		
		if(SendMessageToIRDWrapper(1,120,36,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="CutMultiTask")
	{
		m_edit_para1.GetWindowText(Str,10);
		m_edit_para3.GetWindowText(&Str[10],10);
		m_edit_para4.GetWindowText(&Str[20],20);
		m_edit_para2.GetWindowText(&Str[40],10);
		if(SendMessageToIRDWrapper(1,50,42,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
#ifdef PHASE_3_1
	else if(m_cmb_api_str=="Phase 3.1 hard coded")
	{
		m_edit_para1.GetWindowText(Str,10);
		Str[0]=atoi(Str);
		if(SendMessageToIRDWrapper(1,10,43,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Set_Preorder_size")
	{
		m_edit_para1.GetWindowText(Str,10);
		if(SendMessageToIRDWrapper(1,10,44,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="Get_Preorder_size")
	{
		if(SendMessageToIRDWrapper(1,0,45,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="GetMaxOpenedStreams")
	{
		if(SendMessageToIRDWrapper(1,0,46,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="CompareExtFileWithFAT")
	{
		integer1=m_edit_para1.GetWindowText(Str,MSG_LEN);
		if(SendMessageToIRDWrapper(1,integer1+1,47,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="CheckFreeSpaceListVsFAT")
	{
		if(SendMessageToIRDWrapper(1,0,48,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
#endif /*PHASE_3_1*/
#ifdef GUI_POWER_STATE_SUPPORT
	else if(m_cmb_api_str=="AttachPowerObserver")
	{
		if(SendMessageToIRDWrapper(1,0,200,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="SetPowerState")
	{
		m_edit_para1.GetWindowText(Str,50);
		m_edit_para2.GetWindowText(&Str[50],15+1);
		if(SendMessageToIRDWrapper(1,75,201,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="GetPowerState")
	{
		m_edit_para1.GetWindowText(Str,50);
		if(SendMessageToIRDWrapper(1,50,202,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="GetAvailablePowerStates")
	{
		m_edit_para1.GetWindowText(Str,50);
		if(SendMessageToIRDWrapper(1,50,203,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="PowerReady")
	{
		m_edit_para1.GetWindowText(Str,50);
		m_edit_para2.GetWindowText(&Str[50],15+1);
		if(SendMessageToIRDWrapper(1,75,204,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="PowerStateScript")
	{
		size=m_edit_para5.GetWindowText(Str,200);
		Str[size]='z';
		for(isize=0;isize<size;isize++)
			if(Str[isize]<'0' || ( '9'<Str[isize] && Str[isize]<'A' ) || ('F'<Str[isize] && Str[isize]<'a') || ( 'f'<Str[isize]) || size%2)
			{
				theApp.DoMessageBox("Wrong script!", MB_ICONHAND | MB_OK, 0);
				return;
			}
		m_edit_para1.GetWindowText(&Str[200],15+1);
		m_edit_para2.GetWindowText(&Str[220],15+1);
		if(SendMessageToIRDWrapper(1,250,205,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
#endif /* GUI_POWER_STATE_SUPPORT */

	else if(m_cmb_api_str=="XHddLowInit")
	{
		if(SendMessageToIRDWrapper(1,0,50,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="XHddLowOpen")
	{
		m_edit_para1.GetWindowText(Str,10);
		Str[0]=atoi(Str);

		if(SendMessageToIRDWrapper(1,1,51,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="XHddLowClose")
	{
		m_edit_para1.GetWindowText(Str,10);
		Str[0]=atoi(Str);

		if(SendMessageToIRDWrapper(1,1,52,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="XHddLowGetMaxDrvCnt")
	{
		if(SendMessageToIRDWrapper(1,0,53,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="XHddLowRead")
	{
		m_edit_para1.GetWindowText(Str,10);
		Str[0]=atoi(Str);

		m_edit_para2.GetWindowText(&Str[50],15+1);
		m_edit_para3.GetWindowText(&Str[70],15+1);

		if(SendMessageToIRDWrapper(1,MSG_LEN,54,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="XHddLowWrite")
	{
		m_edit_para1.GetWindowText(Str,10);
		Str[0]=atoi(Str);

		m_edit_para2.GetWindowText(&Str[50],15+1);
		m_edit_para3.GetWindowText(&Str[70],15+1);

		if(SendMessageToIRDWrapper(1,MSG_LEN,55,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="XHddLowFlush")
	{
		m_edit_para1.GetWindowText(Str,10);
		Str[0]=atoi(Str);

		if(SendMessageToIRDWrapper(1,1,56,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="XHddLowGetSerialNum")
	{
		m_edit_para1.GetWindowText(Str,10);
		Str[0]=atoi(Str);

		if(SendMessageToIRDWrapper(1,1,57,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="XHddLowGetStatus")
	{
		m_edit_para1.GetWindowText(Str,10);
		Str[0]=atoi(Str);

		if(SendMessageToIRDWrapper(1,1,58,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="XHddLowChkMediaChng")
	{
		m_edit_para1.GetWindowText(Str,10);
		Str[0]=atoi(Str);

		if(SendMessageToIRDWrapper(1,1,59,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="XHddLowAbort")
	{
		if(SendMessageToIRDWrapper(1,0,60,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="XHddLowDMARead")
	{
		m_edit_para1.GetWindowText(Str,10);
		Str[0]=atoi(Str);

		m_edit_para2.GetWindowText(&Str[50],15+1);
		m_edit_para3.GetWindowText(&Str[70],15+1);

		m_edit_para4.GetWindowText(Str1,10);
		Str[100]=atoi(Str1);

		if(SendMessageToIRDWrapper(1,MSG_LEN,61,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="XHddLowDMAWrite")
	{
		m_edit_para1.GetWindowText(Str,10);
		Str[0]=atoi(Str);

		m_edit_para2.GetWindowText(&Str[50],15+1);
		m_edit_para3.GetWindowText(&Str[70],15+1);

		m_edit_para4.GetWindowText(Str1,10);
		Str[100]=atoi(Str1);

		if(SendMessageToIRDWrapper(1,MSG_LEN,62,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	// Handle of all commands that related to Bad-Sector and ATA Raw command.
	else if(m_cmb_api_str=="Bad Sector in File")
	{
		CString cstr;
		m_edit_para1.GetWindowText(cstr);   /* 1 - File name */ 
		cstr.MakeUpper(); /* keep file names and directories upper case */
		strncpy(Str,cstr,50);

		m_edit_para2.GetWindowText(&Str[50],10);    /* 2 - Offset of first sector */
		m_edit_para3.GetWindowText(&Str[60],10);    /* 3 - Number of BS */
		m_edit_para4.GetWindowText(&Str[70],10);    /* 4 - Sectors Interval */

		if(SendMessageToIRDWrapper(1,100,64,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="Bad Sector in LBA")
	{
		m_edit_para1.GetWindowText(Str,15+1); /* LBA */

		if(SendMessageToIRDWrapper(1,20,65,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}

	else if(m_cmb_api_str=="Bad Sector in Region")
	{
		m_edit_para1.GetWindowText(Str,5);        /* Which region (VFAT-1, ...) */
		m_edit_para2.GetWindowText(&Str[10],10);  /* Offset in Region. */

		if(SendMessageToIRDWrapper(1,30,66,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}


	else if(m_cmb_api_str=="HDDTests GetSupportTests")
	{
		if(SendMessageToIRDWrapper(1,0,300,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="HDDTests ShortTest")
	{
		m_edit_para2.GetWindowText(Str,4);
		if(SendMessageToIRDWrapper(1,1,301,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="HDDTests ExtendedTest")
	{
		m_edit_para2.GetWindowText(Str,4);
		if(SendMessageToIRDWrapper(1,1,302,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="HDDTests SelectiveTest")
	{
		m_edit_para2.GetWindowText(Str,4);
		m_edit_para1.GetWindowText(&Str[4],4);
		m_edit_para5.GetWindowText(&Str[8],200);
		if(SendMessageToIRDWrapper(1,250,303,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="HDDTests LowLevelFormat")
	{
		if(SendMessageToIRDWrapper(1,0,304,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="HDDTests GetSupportInfo")
	{
		if(SendMessageToIRDWrapper(1,0,305,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="HDDTests GetSMART")
	{
		if(SendMessageToIRDWrapper(1,0,306,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="HDDTests GetTemperature")
	{
		if(SendMessageToIRDWrapper(1,0,307,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="HDDTests GetDiskID")
	{
		if(SendMessageToIRDWrapper(1,0,308,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}
	else if(m_cmb_api_str=="HDDTests AbortTest")
	{
		if(SendMessageToIRDWrapper(1,0,309,0,(XUCHAR*)Str,m_chk_synchronize,FS_TIME_OUT)==0 && m_chk_synchronize)
			theApp.DoMessageBox(Str, MB_OK, 0);
	}


	else
	{
		cstr="Error is that :";
		cstr+=m_cmb_api_str;
		cstr+=" is invalid string";
		MessageBox(cstr);
	}
}




BOOL CFileSystemDlg::PreTranslateMessage(MSG* pMsg) 
{
	// TODO: Add your specialized code here and/or call the base class
	static int i=0;
	if(pMsg->message!=0xf && pMsg->message!=0x5 && pMsg->message!=0x101 && pMsg->message!=0x118 && pMsg->message!=0x200 && pMsg->message!=0xa0)
		i++;
	if(pMsg->message==0x100 && pMsg->wParam==0xd)
		SendDlgItemMessage(IDC_BTN_PERFORM,201,1,0);
	return CPropertyPage::PreTranslateMessage(pMsg);
}

/*#ifdef __cplusplus
extern "C"
{
#endif
*/
#include "FileTransfer.h"
#include "XTVFSAPI.h"

extern "C"
{
XSTATUS FSTestsMessageParser(message_item item);
}

XSTATUS SendMessageToIRDWrapper(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data,char synchronize,XULONG timeOut)
{
	FILE_TRANSFER_PIPE file_transfer_pipe;
	file_transfer_pipe=getFileTransferPipe();
	if((file_transfer_pipe==FILE_TRANSFER_OVER_COM) || (file_transfer_pipe==FILE_TRANSFER_OVER_IP))
		return SendMessageToIRD( app_id, length, add1, add2, data, synchronize, timeOut);
	else if(file_transfer_pipe==FILE_TRANSFER_DISK2DISK)
		return Message2IRDDiskOnPCWrapper( app_id, length, add1, add2, data, synchronize, timeOut);
	else
		sprintf((char*)data,"Wrong file transfer pipe = %d",file_transfer_pipe);
	return X_OK;
}

XSTATUS Message2IRDDiskOnPCWrapper(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data,char synchronize,XULONG timeOut)
{
	message_item	IRD_msg;
	XSTATUS	status;
	int             i;

/*	gSynchronize=synchronize;
	gEndOfCommand=0;*/

	IRD_msg.app_id = app_id;
	IRD_msg.add1 = add1;
	IRD_msg.add2 = add2;
//	IRD_MsgCounter++;
//	IRD_msg.counter = IRD_MsgCounter;
	IRD_msg.length=length;
	for (i=0; i<(int)(IRD_msg.length); i++)
	{
		IRD_msg.data[i] = *(data + i);
	}

	status=FSTestsMessageParser(IRD_msg);

/*	while (gSynchronize && !gEndOfCommand)
	{
		if(WaitForSingleObject(eventhan,timeOut)==WAIT_TIMEOUT)
			return 1; //fail
		memcpy(data,gDataString,MSG_LEN);
	}*/
	return status;
}

#define LOG_TOOL_MESSAGE 25

XSTATUS SendMsg2PC(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data)
{
	if(app_id==1 && add1==100)
		SendMessageToCommunicationDLL(LOG_TOOL_MESSAGE,MSG_LEN,10,10,(XUCHAR*)data);
	else
		return X_ERROR;
	return X_OK;
}

/*
#ifdef __cplusplus
}
#endif
*/
