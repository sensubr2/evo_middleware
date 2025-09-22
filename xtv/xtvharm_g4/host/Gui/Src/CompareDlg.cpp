// CompareDlg.cpp : implementation file
//

#include "stdafx.h"
#include <process.h>
#include "Harmonizer.h"
#include "CompareDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CCompareDlg property page

IMPLEMENT_DYNCREATE(CCompareDlg, CPropertyPage)

CCompareDlg::CCompareDlg() : CPropertyPage(CCompareDlg::IDD)
{
	//{{AFX_DATA_INIT(CCompareDlg)
	m_stat_path_left = _T("");
	m_stat_path_right = _T("");
	m_stat_size_left = _T("");
	m_stat_size_right = _T("");
	//}}AFX_DATA_INIT
}

CCompareDlg::~CCompareDlg()
{
}

void CCompareDlg::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CCompareDlg)
	DDX_Control(pDX, IDC_STATIC_RIGHT, m_static_right);
	DDX_Control(pDX, IDC_STATIC_LEFT, m_static_left);
	DDX_Control(pDX, IDC_CMB_COMP_STYLE, m_cmb_comp_style);
	DDX_Control(pDX, IDC_TREE_RIGHT_COMPARE, m_tree_comp_right);
	DDX_Control(pDX, IDC_TREE_LEFT_COMPARE, m_tree_comp_left);
	DDX_Control(pDX, IDC_LIST_RIGHT_COMPARE, m_lbx_comp_right);
	DDX_Control(pDX, IDC_LIST_LEFT_COMPARE, m_lbx_comp_left);
	DDX_Text(pDX, IDC_STATIC_LEFT_PATH, m_stat_path_left);
	DDX_Text(pDX, IDC_STATIC_RIGHT_PATH, m_stat_path_right);
	DDX_Text(pDX, IDC_STAT_SIZE_LEFT, m_stat_size_left);
	DDX_Text(pDX, IDC_STAT_SIZE_RIGHT, m_stat_size_right);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CCompareDlg, CPropertyPage)
	//{{AFX_MSG_MAP(CCompareDlg)
	ON_NOTIFY(TVN_SELCHANGED, IDC_TREE_LEFT_COMPARE, OnSelchangedTreeLeftCompare)
	ON_NOTIFY(TVN_SELCHANGED, IDC_TREE_RIGHT_COMPARE, OnSelchangedTreeRightCompare)
	ON_LBN_SELCHANGE(IDC_LIST_LEFT_COMPARE, OnSelchangeListLeftCompare)
	ON_LBN_SELCHANGE(IDC_LIST_RIGHT_COMPARE, OnSelchangeListRightCompare)
	ON_BN_CLICKED(IDC_BTN_COMPARE, OnBtnPerform)
	ON_CBN_SELCHANGE(IDC_CMB_COMP_STYLE, OnSelchangeCmbCompStyle)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CCompareDlg message handlers
BOOL CCompareDlg::OnInitDialog() 
{
	CPropertyPage::OnInitDialog();
	
	// TODO: Add extra initialization here
	HICON hIcon;
	ilExplorer.Create(17,17,ILC_COLORDDB | ILC_MASK,5,1);
	hIcon=AfxGetApp()->LoadIcon(IDI_ICON_DRIVE);
	ilExplorer.Add(hIcon);
	hIcon=AfxGetApp()->LoadIcon(IDI_ICON_CLSFOLD);
	ilExplorer.Add(hIcon);
	hIcon=AfxGetApp()->LoadIcon(IDI_ICON_OPENFOLD);
	ilExplorer.Add(hIcon);
	m_tree_comp_left.SetImageList(&ilExplorer,TVSIL_NORMAL   );
	m_tree_comp_right.SetImageList(&ilExplorer,TVSIL_NORMAL   );

	gLefthItem=NULL;
	gRighthItem=NULL;

	GetDrives();

	m_lbx_comp_left.SetHorizontalExtent(300);
	m_lbx_comp_right.SetHorizontalExtent(300);

	m_cmb_comp_style.SetCurSel(0);
	UpdateData(FALSE);
	OnSelchangeCmbCompStyle();
	return TRUE;  
}

void CCompareDlg::GetDrives()
{
	HTREEITEM Hitem;
	LPTSTR lptStr=new char[300];
	CString Str;
	char drive[25];
	int i=0/*3(e.z)*/;
	DWORD dw=GetLogicalDriveStrings(100,lptStr);
	while(i<(int)dw-/*2(e.z)*/1)
	{
		i+=sprintf(drive,"%s",&lptStr[i/*+1(e.z)*/])+1;
		Str=drive;
		Str.MakeUpper();
		Hitem=m_tree_comp_left.InsertItem(Str.GetBuffer(25),0,0);
		m_tree_comp_right.InsertItem(drive,0,0);
	}
	delete lptStr;
}

void CCompareDlg::OnSelchangedTreeLeftCompare(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pNMHDR;
	HTREEITEM hItem ;
	int ancestorsIndex=0;
	CString Str,ancestors[20];
	int lastFile=0;

	ancestors[0]=m_tree_comp_left.GetItemText(pNMTreeView->itemNew.hItem);
	hItem=pNMTreeView->itemNew.hItem;
	gLefthItem=pNMTreeView->itemNew.hItem;
	while(hItem=m_tree_comp_left.GetParentItem(hItem))
	{
		ancestorsIndex++;
		ancestors[ancestorsIndex]=m_tree_comp_left.GetItemText(hItem);
	}
	while(ancestorsIndex>=0)
	{
		if(!Str.GetLength())
			Str=Str+ancestors[ancestorsIndex]+"\\";
		else
			Str=Str+ancestors[ancestorsIndex]+"\\\\";
		ancestorsIndex--;
	}
	gPathLeft=Str;
	Str=Str+"*.*";
	int isFold,stam;
	m_tree_comp_left.GetItemImage(pNMTreeView->itemNew.hItem,isFold,stam);

		while(hItem=m_tree_comp_left.GetChildItem(pNMTreeView->itemNew.hItem))
		{
			m_tree_comp_left.DeleteItem(hItem);
		}

	if(!filesCompLeft.FindFile(Str))
		return ;

	m_lbx_comp_left.ResetContent();

	while(!lastFile)
	{
		if(!filesCompLeft.FindNextFile())
			lastFile=1;
		Str=filesCompLeft.GetFileName();
		if(!filesCompLeft.IsDirectory())
			m_lbx_comp_left.AddString(Str);
		else
		{
			if(!filesCompLeft.IsDots())
				hItem=m_tree_comp_left.InsertItem(Str,1,2,pNMTreeView->itemNew.hItem,TVI_SORT);
		}
	}
	*pResult = 0;
}

void CCompareDlg::OnSelchangedTreeRightCompare(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pNMHDR;
	HTREEITEM hItem ;
	int ancestorsIndex=0;
	CString Str,ancestors[20];
	int lastFile=0;
	
	ancestors[0]=m_tree_comp_right.GetItemText(pNMTreeView->itemNew.hItem);
	hItem=pNMTreeView->itemNew.hItem;
	gRighthItem=pNMTreeView->itemNew.hItem;
	while(hItem=m_tree_comp_right.GetParentItem(hItem))
	{
		ancestorsIndex++;
		ancestors[ancestorsIndex]=m_tree_comp_right.GetItemText(hItem);
	}
	while(ancestorsIndex>=0)
	{
		if(!Str.GetLength())
			Str=Str+ancestors[ancestorsIndex]+"\\";
		else
			Str=Str+ancestors[ancestorsIndex]+"\\\\";
		ancestorsIndex--;
	}
	gPathRight=Str;
	Str=Str+"*.*";
	int isFold,stam;
	m_tree_comp_right.GetItemImage(pNMTreeView->itemNew.hItem,isFold,stam);

		while(hItem=m_tree_comp_right.GetChildItem(pNMTreeView->itemNew.hItem))
		{
			m_tree_comp_right.DeleteItem(hItem);
		}

	if(!filesCompRight.FindFile(Str))
		return ;

	m_lbx_comp_right.ResetContent();

	while(!lastFile)
	{
		if(!filesCompRight.FindNextFile())
			lastFile=1;
		Str=filesCompRight.GetFileName();
		if(!filesCompRight.IsDirectory())
			m_lbx_comp_right.AddString(Str);
		else
		{
			if(!filesCompRight.IsDots())
				hItem=m_tree_comp_right.InsertItem(Str,1,2,pNMTreeView->itemNew.hItem,TVI_SORT);
		}
	}
	*pResult = 0;
}



void CCompareDlg::OnSelchangeListLeftCompare() 
{
	char lbxSel[100];
	DWORD fileLength;
	m_stat_path_left=gPathLeft;
	m_lbx_comp_left.GetText(m_lbx_comp_left.GetCurSel(),lbxSel);
	m_stat_path_left+=lbxSel;
	filesCompLeft.FindFile(m_stat_path_left.GetBuffer(100));
	filesCompLeft.FindNextFile();
	fileLength=filesCompLeft.GetLength();
	ltoa(fileLength,lbxSel,10);
	m_stat_size_left="SIZE= ";
	m_stat_size_left+=lbxSel;
	UpdateData(FALSE);
}

void CCompareDlg::OnSelchangeListRightCompare() 
{
	char lbxSel[100];
	DWORD fileLength;
	m_stat_path_right=gPathRight;
	m_lbx_comp_right.GetText(m_lbx_comp_right.GetCurSel(),lbxSel);
	m_stat_path_right+=lbxSel;
	filesCompRight.FindFile(m_stat_path_right.GetBuffer(100));
	filesCompRight.FindNextFile();
	fileLength=filesCompRight.GetLength();
	ltoa(fileLength,lbxSel,10);
	m_stat_size_right="SIZE= ";
	m_stat_size_right+=lbxSel;
	UpdateData(FALSE);
}

void CCompareDlg::OnBtnPerform() 
{
	SPECIFIC_CHECKING_INFO sfi;
	char kindofcomp[50];
	XSTATUS ret_val;
	CString tmpLogPath=m_stat_path_left;
	if(m_stat_path_left.IsEmpty())
	{
		MessageBox("Please choose file/s to check and then perform the checking","File Unchecked",MB_ICONERROR);
		return;
	}
	m_cmb_comp_style.GetLBText(m_cmb_comp_style.GetCurSel(),kindofcomp);

	if(!strcmp(kindofcomp,"Binary comparing"))
	{
		if(m_stat_path_right.IsEmpty())
		{
			MessageBox("Please choose a file in the right side to compare and then perform the checking","File Unchecked",MB_ICONERROR);
			return;
		}
		sfi.kindOfChecking=BINARY_COMPARING;
		tmpLogPath+=".bin_log";
		ret_val=CheckFiles(m_stat_path_left.GetBuffer(100),m_stat_path_right.GetBuffer(100),tmpLogPath.GetBuffer(100),sfi);
	}
	else if(!strcmp(kindofcomp,"Event comparing"))
	{
		if(m_stat_path_right.IsEmpty())
		{
			MessageBox("Please choose a file in the right side to compare and then perform the checking","File Unchecked",MB_ICONERROR);
			return;
		}
		sfi.kindOfChecking=COMPARE_EVENT;
		tmpLogPath+=".eve_log";
		ret_val=CheckFiles(m_stat_path_right.GetBuffer(100),m_stat_path_left.GetBuffer(100),tmpLogPath.GetBuffer(100),sfi);
	}
	else if(!strcmp(kindofcomp,"Tick checking"))
	{
		if(chk_file_prop_dlg.DoModal()==IDOK)
		{
			sfi.kindOfChecking = CHECK_TICKS_INTERVAL;
			sfi.JustTicks = (XBOOL)chk_file_prop_dlg.g_justTicks;
			sfi.TimerUnitsPerSecond = chk_file_prop_dlg.g_timerUnitsPerSecond;
			sfi.MinTimeBetweenRaspTicks = chk_file_prop_dlg.g_minTimeBetweenEvents;
			sfi.MaxTimeBetweenRaspTicks = chk_file_prop_dlg.g_maxTimeBetweenEvents;
		}
		else return;
		tmpLogPath+=".tick_log";
		ret_val=CheckFiles(m_stat_path_left.GetBuffer(100),NULL,tmpLogPath.GetBuffer(100),sfi);
	}
	else if(!strcmp(kindofcomp,"Payload Validation (PLU)"))
	{
		if(m_stat_path_right.IsEmpty())
		{
			MessageBox("Please choose a file in the right side to compare and then perform the checking","File Unchecked",MB_ICONERROR);
			return;
		}
		sfi.kindOfChecking = CHECK_PAYLOADS;
		tmpLogPath += ".pld_log";
		ret_val=CheckFiles(m_stat_path_right.GetBuffer(100),m_stat_path_left.GetBuffer(100),tmpLogPath.GetBuffer(100),sfi);
	}
	else return;
	if(MessageBox("Operation has finished \nClick OK to launch the log file.\nThe log file contains a detailed analysis of the test run.","launch log",MB_OK | MB_ICONINFORMATION)==IDOK)
		_spawnlp(_P_NOWAIT,"notepad","notepad",tmpLogPath.GetBuffer(100),NULL);
}

void CCompareDlg::OnSelchangeCmbCompStyle() 
{
	char kindofcomp[50];

	m_cmb_comp_style.GetLBText(m_cmb_comp_style.GetCurSel(),kindofcomp);

	if(!strcmp(kindofcomp,"Binary comparing"))
	{
		m_tree_comp_right.EnableWindow();
		m_lbx_comp_right.ShowWindow(SW_SHOW);
		m_static_left.SetWindowText("Left");
		m_static_right.SetWindowText("Right");
	}
	else if(!strcmp(kindofcomp,"Event comparing"))
	{
		m_tree_comp_right.EnableWindow();
		m_lbx_comp_right.ShowWindow(SW_SHOW);
		m_static_left.SetWindowText("Host");
		m_static_right.SetWindowText("Target");
	}
	else if(!strcmp(kindofcomp,"Tick checking"))
	{
		m_tree_comp_right.EnableWindow(FALSE);
		m_lbx_comp_right.ShowWindow(SW_HIDE);
		m_static_left.SetWindowText("File with Ticks");
		m_static_right.SetWindowText("");
	}
	else if(!strcmp(kindofcomp,"Payload Validation (PLU)"))
	{
		m_tree_comp_right.EnableWindow();
		m_lbx_comp_right.ShowWindow(SW_SHOW);
		m_static_left.SetWindowText("PLU File");
		m_static_right.SetWindowText("F2P File");
	}
}
