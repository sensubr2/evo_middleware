// FileTransfer.cpp : implementation file
//

#include "stdafx.h"

#ifdef DISK2DISK_FILE_TRANSFER
extern "C"
{
#include "XTVFSAPI.h"
#include "transfer.h"
}

#include "Harmonizer.h"

// Supported File Systems
#include "XExpPcWinFS.h"
#include "XExpPcXTVFS.h"
#include "XExpSerialCom.h"


#include "FileTransfer.h"


extern "C"
{
typedef void XTVFSPC_CLBK_FUNC(unsigned long func_id,void *data,unsigned long length);
static CFileTransfer *stat_file_trans_obj;
void XtvFsPC_Clbk_Func(unsigned long func_id,void *data,unsigned long length);


DWORD WINAPI CopyTask( LPVOID lpParam ) ;

typedef enum{
	PC2STB					=	0,
	STB2PC					=	1,
}FILE2COPY;

static FILE2COPY pc2stb_stb2pc;

}

static UINT UWM_EDIT_COMPLETE = ::RegisterWindowMessage(UWM_EDIT_COMPLETE_MSG);
#endif /* DISK2DISK_FILE_TRANSFER */



// local definitions

/* XH_LCIT - LIST CTRL ITEM TYPE*/
#define XH_LCIT_NONE     0x0000
#define XH_LCIT_DOT      0x1000
#define XH_LCIT_FOLDER   0x2000
#define XH_LCIT_FILE     0x4000



// Define host tree and target tree
#define EXPLORER_TARGET    1
#define EXPLORER_HOST      2 

#define COPY_BUFFER_SIZE_MAX   (1024*8)
#define COPY_BUFFER_SIZE_SMALL (1024*2)

static FILE_TRANSFER_PIPE file_transfer_pipe;
static BOOL               isXtvFsPCInitialized=FALSE;
static int                target_drive_num=1;
static unsigned int       com_port_send_delay = 100;


// Set File Transfer Type
void setFileTransferPipe(FILE_TRANSFER_PIPE v_file_transfer_pipe)
{
    file_transfer_pipe=v_file_transfer_pipe;
}

// Get File transfer
FILE_TRANSFER_PIPE getFileTransferPipe()
{
    return file_transfer_pipe;
}

// Set XTVFS Initialized
void setXtvFsPCInitialized(BOOL _isXtvFsPCInitialized)
{
    isXtvFsPCInitialized=_isXtvFsPCInitialized;
}

// Get XTVFS Initialized
BOOL getXtvFsPCInitialized()
{
    return isXtvFsPCInitialized;
}

// Set Target Drive number
void setTargetDriveNum(int _target_drive_num)
{
    target_drive_num=_target_drive_num;
}

// Get Target Drive number
int getTargetDriveNum()
{
    return target_drive_num;
}

// Set Com port send delay
void setComPortSendDelay(unsigned int _com_port_send_delay)
{
    com_port_send_delay=_com_port_send_delay;
}
// Get Com port send delay
unsigned int getComPortSendDelay()
{
    return com_port_send_delay;
}



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CFileTransfer property page

IMPLEMENT_DYNCREATE(CFileTransfer, CPropertyPage)

CFileTransfer::CFileTransfer() : CPropertyPage(CFileTransfer::IDD)
{
	//{{AFX_DATA_INIT(CFileTransfer)
	m_statxt_target = _T("");
	m_stat_target_path = _T("");
	m_statxt_host = _T("");
	/* it was under ifdef DSS_PLATFORM */
	m_chk_swap_endians = TRUE; /* ilya: TRUE on all current platforms */
	//}}AFX_DATA_INIT

	pPCWinExplorer = new XExpPcWinFS();
}

CFileTransfer::~CFileTransfer()
{
	delete pPCWinExplorer;
}

void CFileTransfer::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CFileTransfer)
	DDX_Control(pDX, IDC_STATIC_PROGRESS_TEXT, m_stat_progress_text);
	DDX_Control(pDX, IDC_BUTTON_STOP_COPY, m_btnStopCopy);
	DDX_Control(pDX, IDC_STATXT_TARGET, m_status_target);
	DDX_Control(pDX, IDC_STATXT_HOST, m_status_host);
	DDX_Control(pDX, IDC_EDIT_TARGET_PATH, m_edit_target_path);
	DDX_Control(pDX, IDC_EDIT_HOST_PATH, m_edit_host_path);
	DDX_Control(pDX, IDC_LIST_TARGET, m_lbx_target);
	DDX_Control(pDX, IDC_LIST_HOST, m_lbx_host);
	DDX_Control(pDX, IDC_TREE_TARGET, m_tree_target);
	DDX_Control(pDX, IDC_TREE_HOST, m_tree_host);
	DDX_Text(pDX, IDC_STATXT_TARGET, m_statxt_target);
	DDX_Text(pDX, IDC_STATXT_HOST, m_statxt_host);
	DDX_Control(pDX, IDC_STATIC_PROGRESS, m_stat_progress);
	DDX_Control(pDX, IDC_PROGRESS_TRANS, m_progress_trans);
	DDX_Check(pDX, IDC_CHK_SWAP_EN, m_chk_swap_endians);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CFileTransfer, CPropertyPage)
	ON_REGISTERED_MESSAGE(UWM_EDIT_COMPLETE, OnEditComplete)
	//{{AFX_MSG_MAP(CFileTransfer)
	ON_NOTIFY(TVN_SELCHANGED, IDC_TREE_HOST, OnSelchangedTreeHost)
	ON_NOTIFY(TVN_SELCHANGED, IDC_TREE_TARGET, OnSelchangedTreeTarget)
	ON_WM_TIMER()
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_HOST, OnItemchangedListHost)
	ON_NOTIFY(LVN_BEGINDRAG, IDC_LIST_HOST, OnBegindragList)
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONUP()
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_TARGET, OnItemchangedListTarget)
	ON_NOTIFY(LVN_KEYDOWN, IDC_LIST_TARGET, OnKeydownListTarget)
	ON_WM_RBUTTONUP()
	ON_NOTIFY(NM_RCLICK, IDC_LIST_TARGET, OnRclickListTarget)
	ON_WM_CAPTURECHANGED()
	ON_BN_CLICKED(IDC_CHK_SWAP_EN, OnChkSwapEn)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_HOST, OnDblclkListHost)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_TARGET, OnDblclkListTarget)
	ON_NOTIFY(LVN_DELETEALLITEMS, IDC_LIST_HOST, OnDeleteallitemsListHost)
	ON_NOTIFY(LVN_DELETEALLITEMS, IDC_LIST_TARGET, OnDeleteallitemsListTarget)
	ON_NOTIFY(LVN_KEYDOWN, IDC_LIST_HOST, OnKeydownListHost)
	ON_BN_CLICKED(IDC_BUTTON_STOP_COPY, OnButtonStopCopy)
	ON_BN_CLICKED(IDC_HOST_RESET, OnHostReset)
	ON_NOTIFY(LVN_BEGINDRAG, IDC_LIST_TARGET, OnBegindragList)
	ON_WM_PAINT()
	ON_COMMAND(ID_MENU_CREATE,OnMenuCreate)
	ON_COMMAND(ID_MENU_DELETE,OnMenuDelete)
	ON_COMMAND(ID_MENU_RENAME,OnMenuRename)
	ON_COMMAND(ID_MENU_PROP,OnMenuProperties)
	ON_BN_CLICKED(IDC_TARGET_RESET, OnTargetReset)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CFileTransfer message handlers


/****************************************************************************************/
/*  Public GUI Message Handler 
/****************************************************************************************/


BOOL CFileTransfer::OnInitDialog() 
{
	CPropertyPage::OnInitDialog();
	
	// TODO: Add extra initialization here
	

   	m_HFSExp_Target.pList        = &m_lbx_target;
	m_HFSExp_Target.pTree        = &m_tree_target;
	m_HFSExp_Target.pPathEditor  = &m_edit_target_path;
	m_HFSExp_Target.pStatusBar   = &m_status_target;
	m_HFSExp_Target.pXExplorerFS = NULL;
	m_HFSExp_Target.ftType       = FT_NONE;
	m_HFSExp_Target.Param        = NULL;


	m_HFSExp_host.pList          = &m_lbx_host;
	m_HFSExp_host.pTree          = &m_tree_host;
	m_HFSExp_host.pPathEditor    = &m_edit_host_path;
	m_HFSExp_host.pStatusBar     = &m_status_host;
	m_HFSExp_host.pXExplorerFS   = NULL;
	m_HFSExp_host.ftType         = FT_NONE;
	m_HFSExp_host.Param          = NULL;


	
	HICON hIcon;
	ilExplorer.Create(17,17,ILC_COLORDDB | ILC_MASK,5,1);
	hIcon=AfxGetApp()->LoadIcon(IDI_ICON_DRIVE);
	ilExplorer.Add(hIcon);
	hIcon=AfxGetApp()->LoadIcon(IDI_ICON_CLSFOLD);
	ilExplorer.Add(hIcon);
	hIcon=AfxGetApp()->LoadIcon(IDI_ICON_OPENFOLD);
	ilExplorer.Add(hIcon);
	hIcon=AfxGetApp()->LoadIcon(IDI_ICON_NDS);
	ilExplorer.Add(hIcon);
	//m_tree_host.SetImageList(&ilExplorer,TVSIL_NORMAL   );
	//m_tree_target.SetImageList(&ilExplorer,TVSIL_NORMAL   );
	//m_lbx_target.SetImageList(&ilExplorer,LVSIL_SMALL );


	// get handle to the System's Image List
	HIMAGELIST hSysImageList;
	SHFILEINFO shellinfo;

	hSysImageList = (HIMAGELIST) SHGetFileInfo (_T("C:\\"),
										   0,
										   &shellinfo,
										   sizeof(shellinfo),
										   SHGFI_SYSICONINDEX | SHGFI_SMALLICON);
	ASSERT (hSysImageList);
	CImageList* pSysImageList = CImageList::FromHandle(hSysImageList);
	ASSERT (pSysImageList);


	m_lbx_host   .SetImageList(pSysImageList,LVSIL_SMALL);
	m_lbx_target .SetImageList(pSysImageList,LVSIL_SMALL);
	m_tree_host  .SetImageList(pSysImageList,TVSIL_NORMAL);
	m_tree_target.SetImageList(pSysImageList,TVSIL_NORMAL);

		SHGetFileInfo (_T("C:\\"),0,&shellinfo,sizeof(shellinfo),
										   SHGFI_ICON | SHGFI_SMALLICON);
	m_iIconDrive = shellinfo.iIcon;

	SHGetFileInfo (_T("C:\\Program Files"),0,&shellinfo,sizeof(shellinfo),
										   SHGFI_ICON | SHGFI_SMALLICON);
	m_iIconFolderClose = shellinfo.iIcon;
	 
	SHGetFileInfo (_T("C:\\Program Files"),0,&shellinfo,sizeof(shellinfo),
										   SHGFI_ICON | SHGFI_OPENICON |SHGFI_SMALLICON);
	m_iIconFolderOpen = shellinfo.iIcon;



	gTarget_hItem=NULL;
	gHosthItem=NULL;

	m_host_fs_type     = FT_LOCAL_WIN32;
    m_target_fs_type   = FT_LOCAL_WIN32;

	gIsTargetAvailable=0;
    m_DisableTreeSelect = false;

	// send this object to Engine
	//SendFileManipulatingObj(this);

	m_bDragging = FALSE;
//    m_pSrcListCtrl = NULL;
	//m_HostDragging = FALSE;
	//m_TargetDragging = FALSE;

	m_progress_trans.SetRange(0,100);

	isXtvFsPCInitialized=FALSE;

	stat_file_trans_obj=this;
	SetXtvFsPcCallBackFunction(XtvFsPC_Clbk_Func);
	

	// Get Endians setting from Registry
	CString sSwapEndians;
	CHarmRegistry::GetValue(CHarmRegistry::HARM_KEY_FILE_TRANSF_DONT_SWAP_ENDIANS, sSwapEndians);

	sSwapEndians.MakeUpper();

	// Update Endians
	if(sSwapEndians ==  "DONT")
	{	
		m_chk_swap_endians=1;
		UpdateData(FALSE);


		/*ilya : just say no*/
		CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_FILE_TRANSF_DONT_SWAP_ENDIANS,"DONT", TRUE);
	}

	OnChkSwapEn();

	UpdateData(FALSE);

    ChangeHFSExplorerType(&m_HFSExp_Target,FT_LOCAL_WIN32,0);
    ChangeHFSExplorerType(&m_HFSExp_host,FT_LOCAL_WIN32,0);
    

	/* Reset Copy Parameters */
	m_Copy_Running = FALSE;

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}


void CFileTransfer::ChangeHFSExplorerType_target(FILE_SYSTEM_TYPE FSystemType,void *Param)
{
	// Check if the File Transfer type has been changed
     if (m_HFSExp_Target.ftType == FSystemType)
         return;

    ChangeHFSExplorerType(&m_HFSExp_Target,FSystemType,Param);
    return;
}

void CFileTransfer::ChangeHFSExplorerType_host(FILE_SYSTEM_TYPE FSystemType,void *Param)
{
	// Check if the File Transfer type has been changed
    if (m_HFSExp_host.ftType == FSystemType)
        return;

    ChangeHFSExplorerType(&m_HFSExp_host,FSystemType,Param);
    return;
}

void CFileTransfer::ChangeHFSExplorerType(HFSExplorer* pHFSExp,FILE_SYSTEM_TYPE FSystemType,void* Param)
{
    int  driveNum;
	char driveName[10];
	int i;
    int stat = 0;
    CString msg;

    // delete old File System type (if any)
    if (pHFSExp->pXExplorerFS != NULL)
    {        
		// If Copy is in process - Kill Copy
		if (m_Copy_Running == TRUE)
		{
			if(MessageBox("Failure - File copying is in process\n\nPlease stop copy first...", "Harmonizer",MB_ICONEXCLAMATION ) == IDOK)
			return;
		}

		// Reset all values
        delete pHFSExp->pXExplorerFS;
        pHFSExp->pXExplorerFS = NULL;
        pHFSExp->pTree->DeleteAllItems();
        pHFSExp->pList->DeleteAllItems();
        pHFSExp->pPathEditor->SetWindowText("");
        pHFSExp->pStatusBar->SetWindowText("");
		pHFSExp->Param = NULL;

    }
    // Set the new Type
    pHFSExp->ftType = FSystemType;
	pHFSExp->Param  = Param;

    switch(FSystemType)
    {
    case FT_OVER_HI_SPEED_XTVFS:
   //     break;
    case FT_LOCAL_WIN32:
        pHFSExp->pXExplorerFS   = new XExpPcWinFS();
        pHFSExp->pXExplorerFS->FSOpenConnection(NULL);
        break;

     case FT_LOCAL_XTVFS:
        pHFSExp->pXExplorerFS = new XExpPcXTVFS();
        stat = pHFSExp->pXExplorerFS->FSOpenConnection(Param);
        if (stat == XEXP_ERROR)
        {
            msg.Format("Fail to Open XTVFS FileSystem on Physical Drive: %d",Param);
            MessageBox((LPCTSTR)msg,"XApp Low");
        }
        break;
    case FT_OVER_COM_XTVFS:
        pHFSExp->pXExplorerFS = new XExpSerialCom();
        stat = pHFSExp->pXExplorerFS->FSOpenConnection(Param);
        if (stat == XEXP_ERROR)
        {
            msg.Format("Fail to Open XTVFS FileSystem on Serial Communication: (%d ms)",Param);
            MessageBox((LPCTSTR)msg,"XApp Low");
        }
        break;
    case FT_OVER_IP_XTVFS:
        pHFSExp->pXExplorerFS = NULL;
        break;
    default:
        pHFSExp->pXExplorerFS = NULL;
        break;
    }

    // Check if we able to create new FS
    if (pHFSExp->pXExplorerFS != NULL)
    {

	    driveNum = pHFSExp->pXExplorerFS->GetNumOfDrives();

	    for (i=0;i<driveNum;i++)
	    {
		    pHFSExp->pXExplorerFS->GetDrives(i,driveName,10);
		    pHFSExp->pTree->InsertItem(driveName,m_iIconDrive,m_iIconDrive);
	    }

   
        // if there is some partition on the disk - Select the first one
        if (driveNum != 0)
        {
            // Select the first item
            pHFSExp->pTree->SelectItem(pHFSExp->pTree->GetRootItem());
        }
    }
    return;
}
                                        

void CFileTransfer::OnSelchangedTreeHost(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pNMHDR;
	// TODO: Add your control notification handler code here
    *pResult = 0;


	if (pNMTreeView->itemNew.hItem == NULL)
		return;
	
	
	OnSelchangedTree(&m_HFSExp_host,pNMTreeView->itemNew.hItem); 

	return;
}

void CFileTransfer::OnSelchangedTreeTarget(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pNMHDR;
	// TODO: Add your control notification handler code here

    if (pNMTreeView->itemNew.hItem == NULL)
		return;

    OnSelchangedTree(&m_HFSExp_Target,pNMTreeView->itemNew.hItem); 
    return;


	*pResult = 0;
}



void CFileTransfer::OnSelchangedTree(HFSExplorer* pHFSExp,HTREEITEM hItem) 
{

	// Refresh the tree
	RefreshTree(pHFSExp, hItem,true);
	
	return;
}



void CFileTransfer::OnDblclkListHost(NMHDR* pNMHDR, LRESULT* pResult) 
{
	// TODO: Add your control notification handler code here
	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;

	OnDblclkList(&m_HFSExp_host, pNMListView);

	*pResult = 0;
	return;
}

void CFileTransfer::OnDblclkListTarget(NMHDR* pNMHDR, LRESULT* pResult) 
{
	// TODO: Add your control notification handler code here
	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;

	OnDblclkList(&m_HFSExp_Target, pNMListView);
	
	*pResult = 0;
	return;
}


void CFileTransfer::OnDblclkList(HFSExplorer* pHFSExp,NM_LISTVIEW* pNMListView) 
{
	CString listName;
	CString treeName;
	HTREEITEM hItem = NULL;
	int itemdata;

	// Check if there is something was selected
	if (pNMListView->iItem == -1)
		return;


	// Get the data from the selcted item
	itemdata = pHFSExp->pList->GetItemData(pNMListView->iItem);

	/** If we double-click on folder, we enter inside this folser **/
	if (itemdata & XH_LCIT_FOLDER)
	{
		/* Is Folder */
		
		// Get the name from ListCtrl
		listName = pHFSExp->pList->GetItemText(pNMListView->iItem,0);

		// Get handle of the selected item in TreeView (the father of request one)
		hItem = pHFSExp->pTree->GetSelectedItem();
		
		// serch for the same folder name, but in the TreeCtrl
		if (pHFSExp->pTree->ItemHasChildren(hItem))
		{
			// get first child handle
			hItem = pHFSExp->pTree->GetChildItem(hItem);

			while (hItem != NULL)
			{
				treeName = pHFSExp->pTree->GetItemText(hItem);
				if (listName == treeName)
				{
					// if it is the same name, so we found the right folder
					break;
				}
				// get next child handle
				hItem = pHFSExp->pTree->GetNextItem(hItem, TVGN_NEXT);			
			}
			
			pHFSExp->pTree->SelectItem(hItem);
		}	
	}

	/** If we double-click on double-dot ('..'), we go one level up **/
	if (itemdata & XH_LCIT_DOT)
	{
		/* Is Dot Dot */

		// Get handle of selected item in tree
		hItem = pHFSExp->pTree->GetSelectedItem();

		// Get the handle of his father
		hItem =pHFSExp->pTree->GetParentItem(hItem);

		// select the father
		pHFSExp->pTree->SelectItem(hItem);

	}
}


void CFileTransfer::OnDeleteallitemsListHost(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;
	// TODO: Add your control notification handler code here
	this->SetDlgItemText(IDC_STATXT_HOST,"");
	*pResult = 0;
}

void CFileTransfer::OnDeleteallitemsListTarget(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;
	// TODO: Add your control notification handler code here
	this->SetDlgItemText(IDC_STATXT_TARGET,"");
	*pResult = 0;
}





LRESULT CFileTransfer::OnEditComplete(WPARAM wParam , LPARAM lParam)
{

	CString Path;
	HTREEITEM hItem;
    HFSExplorer* pHFSExp = NULL;


	// Set pointer to Tree Control
	switch(wParam)
	{
	case IDC_EDIT_HOST_PATH:
        pHFSExp   = &m_HFSExp_host;
		break;

	case IDC_EDIT_TARGET_PATH: 
        pHFSExp   = &m_HFSExp_Target;
		break;

	default:
		return 0;
	}


    //pHFSExp->pTree->SelectItem(NULL);

	// Get new the path
	pHFSExp->pPathEditor->GetWindowText(Path);

	// find the selected item
    hItem = getTreeItem(pHFSExp,Path,NULL);


    // If the path do not exist - do nothing
	if (hItem == NULL)
	{
		return 0;
	}

    // TODO: Delete the next line
	// Update member host path
	m_stat_host_path = Path;                   

    // TODO: Delete the next line
	// update global member 
	gHosthItem=hItem;

    // Select the requested item
	pHFSExp->pTree->SelectItem(hItem);
	


    return 0;
} 



void CFileTransfer::OnItemchangedListHost(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;
	// TODO: Add your control notification handler code here

    OnItemchangedList(&m_HFSExp_host, pNMListView);


	*pResult = 0;
}

void CFileTransfer::OnItemchangedListTarget(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;
	// TODO: Add your control notification handler code here

    OnItemchangedList(&m_HFSExp_Target, pNMListView);


	*pResult = 0;
}

void CFileTransfer::OnItemchangedList(HFSExplorer* pHFSExp,NM_LISTVIEW* pNMListView) 
{
    CString fileName = "";
	CString Path = ""; 
	CFileFind fileFinder;
	char tcharbuf[100];
	INT64 fileSize = 0;
	int itemData = 0;

    xFileInfo FileInfo;

	/* States
	     selected = b00000001
		 focused  = b00000010
	*/

	/* case old state was un-focus and un-selected
	   and new state is focus and selected
	*/
	if(((pNMListView)->uOldState==0) && ((pNMListView)->uNewState==3))
	{
        itemData = pHFSExp->pList->GetItemData(pNMListView->iItem);
        fileName = pHFSExp->pList->GetItemText(pNMListView->iItem,0);

	
		if (itemData & XH_LCIT_FILE)
		{
            /* Is file */
            
            Path = getTreePath(pHFSExp->pTree,pHFSExp->pTree->GetSelectedItem());	
			Path += fileName;

            pHFSExp->pXExplorerFS->GetFileInfo(Path,&FileInfo);
           

            //fileSize =  FileInfo.fsHigh;
            //fileSize =  fileSize * (MAXDWORD+1);
            //fileSize +=FileInfo.fsLow;

			fileSize = FileInfo.fsHigh;
			fileSize = fileSize<<32;
			fileSize +=FileInfo.fsLow; 

			sprintf(tcharbuf,"%s - %s bytes",fileName.GetBuffer(15),int64_toString(fileSize));
		}
		else
		{
			/* Is Folder */
			sprintf(tcharbuf,"%s ",fileName);
		}
        pHFSExp->pStatusBar->SetWindowText(tcharbuf);
		//this->SetDlgItemText(IDC_STATXT_HOST,tcharbuf);
	}


	/* case old state was selected
	   and new state is un-selected
	*/
	if(((pNMListView)->uOldState==1) && ((pNMListView)->uNewState==0))
	{
		sprintf(tcharbuf,"None");
		//this->SetDlgItemText(IDC_STATXT_HOST,tcharbuf);
         pHFSExp->pStatusBar->SetWindowText(tcharbuf);
	}

}


/****************************************************************************************/
/*  Private Working Functions
/****************************************************************************************/


/* Sort two items in ListView */
int CALLBACK CFileTransfer::ListViewCompareProc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
   
	// lParamSort contains a pointer to the list view control.
   // The lParam of an item is just its index.
   CListCtrl* pListCtrl = (CListCtrl*)lParamSort;
   
   int ret = ((lParam1>lParam2)?1:-1);
   

   return ret;
}


/* Get Path From Item */
CString CFileTransfer::getTreePath(const CTreeCtrl* pTree ,HTREEITEM hItem)
{
	CString Path;
	Path.Empty();

	if (hItem == NULL)
		return Path;


	if (pTree == NULL)
		return Path;

	// Build the directory path
	Path = pTree->GetItemText(hItem) + '\\';
	while(hItem=pTree->GetParentItem(hItem))
	{
		Path = pTree->GetItemText(hItem) + '\\' + Path;
	}
	// find the first double backslash - and remove one backslash
	Path.Replace("\\\\","\\");


	return Path;	
}

/* Get Tree Item from Path */
HTREEITEM CFileTransfer::getTreeItem(HFSExplorer* pHFSExp,CString Path,HTREEITEM hRootItem)
{
	HTREEITEM hItem;
	CString   folder;
	CString   itemText;
	int       nCount = 0;
	int length;

	// Find the first backslash
	nCount = Path.Find('\\',0);

	// if we dont found backslash, then retrieve the string length
	if (nCount == -1)
		nCount = Path.GetLength();

	// Extract the first (root) folder from the Path
	folder = Path.Left(nCount);
	

    // Get the first item
    if (hRootItem == NULL)
        hItem = pHFSExp->pTree->GetRootItem();
    else
        hItem = pHFSExp->pTree->GetChildItem(hRootItem);

	while (hItem != NULL)
	{
		itemText = pHFSExp->pTree->GetItemText(hItem);
		itemText.Remove('\\');  // remove '\' at end of string, (if exist)

		if (folder.CompareNoCase(itemText) == 0)
		{
            /* we found out the Item */

            // truncate the path, from the left
			length = Path.GetLength();
			Path = Path.Right(length - nCount-1);

			// If the path is empty, then we found the Item (Stop recursive)
			if (Path.IsEmpty())
				return hItem;


			/* else, call recursive to the next level */

            // refresh all item sons, from FAT (from the HDD)
            RefreshTree(pHFSExp,hItem,false);

            // ** Recursion **
            // calling my self in the next level
            hItem = getTreeItem(pHFSExp,Path,hItem);
			return hItem;
		}
		else
		{
				hItem = pHFSExp->pTree->GetNextItem(hItem,TVGN_NEXT);
		}
	}

    // Path don't exist - make "Beep"
	MessageBeep(-1);
	return hItem;
}
	










void CFileTransfer::OnTimer(UINT nIDEvent) 
{
	// TODO: Add your message handler code here and/or call default
	m_statxt_target="failed to contact target!";
	this->SetDlgItemText(IDC_STATXT_TARGET,m_statxt_target);
	KillTimer(timerID);
	this->EnableWindow();
	CPropertyPage::OnTimer(nIDEvent);
}


/****************************************************************************************/
/*  Drag&Drop Functions
/****************************************************************************************/

void CFileTransfer::OnBegindragList(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;
	// TODO: Add your control notification handler code here
	
    //RECORD THE INDEX OF THE ITEM BEIGN DRAGGED AS m_nDragIndex
    m_nDragIndex = (pNMListView)->iItem;

    //RECORD THE POINTER TO LIST WINDOW BEIGN DRAGGED AS m_pDragWnd
    m_pDragWnd = this->GetDlgItem((((pNMListView)->hdr).idFrom));
   
        
    //CREATE A DRAG IMAGE FROM THE CENTER POINT OF THE ITEM IMAGE
    POINT pt;
    pt.x = 8;
    pt.y = 8;
  
    m_pDragImage = ((CListCtrl*)m_pDragWnd)->CreateDragImage(m_nDragIndex, &pt);
    m_pDragImage->BeginDrag(0, CPoint (8, 8));
    m_pDragImage->DragEnter(GetDesktopWindow(), (pNMListView)->ptAction);
        
    //SET THE FLAGS INDICATING A DRAG IN PROGRESS
    m_bDragging = TRUE;
      
    //CAPTURE ALL MOUSE MESSAGES IN CASE THE USER DRAGS OUTSIDE OF THE VIEW
    SetCapture();
	
	
	*pResult = 0;
}


void CFileTransfer::OnMouseMove(UINT nFlags, CPoint point) 
{
	// TODO: Add your message handler code here and/or call default
	if( m_bDragging )
    {
        m_ptDropPoint = point;
        ClientToScreen(&m_ptDropPoint);
                
        //MOVE THE DRAG IMAGE
        m_pDragImage->DragMove(m_ptDropPoint);
                
        //TEMPORARILY UNLOCK WINDOW UPDATES
        m_pDragImage->DragShowNolock(FALSE);                
                
        //CONVERT THE DROP POINT TO CLIENT CO-ORDIANTES
        m_pDropWnd = WindowFromPoint(m_ptDropPoint);
        m_pDropWnd->ScreenToClient(&m_ptDropPoint);

 /*       int iOverItem;
        int iTopItem;
        int iBottomItem;

   //     if (m_pDropWnd->GetSafeHwnd() == m_pDragWnd->GetSafeHwnd())
    //        goto exit;
   //     if (m_pDropWnd->GetSafeHwnd() != m_HFSExp_host.pList->GetSafeHwnd())
   //         goto exit;


        // Make sure the focus is set to the list view control.
       // m_lbx_host.SetFocus();


        //SCROLL VIEW IF NECESSARY
        iOverItem = ((CListCtrl*)m_pDropWnd)->HitTest(m_ptDropPoint);
        iTopItem = ((CListCtrl*)m_pDropWnd)->GetTopIndex();
        iTopItem = m_lbx_host.GetTopIndex();

        iBottomItem = iTopItem + ((CListCtrl*)m_pDropWnd)->GetCountPerPage() - 1;

        if (iOverItem == -1)
            goto exit;

  //      ((CListCtrl*)m_pDropWnd)->SetItemState(iOverItem, LVIS_SELECTED, LVIS_SELECTED);

 /*       if ((iOverItem == iTopItem) && (iTopItem != 0))
        {
            ((CListCtrl*)m_pDropWnd)->EnsureVisible(iOverItem - 1, false);
            ::UpdateWindow(m_lbx_host.m_hWnd);
        }
        else if ((iOverItem == iBottomItem) && (iBottomItem != (m_lbx_host.GetItemCount() - 1)))
        {
            ((CListCtrl*)m_pDropWnd)->EnsureVisible(iOverItem + 1, false);
            ::UpdateWindow(m_lbx_host.m_hWnd);
        }
        
exit:*/
        //LOCK WINDOW UPDATES
        m_pDragImage->DragShowNolock(TRUE);
    }
	CPropertyPage::OnMouseMove(nFlags, point);
}



void CFileTransfer::OnLButtonUp(UINT nFlags, CPoint point) 
{
	// TODO: Add your message handler code here and/or call default
	if( m_bDragging )
    {
        //RELEASE THE MOUSE CAPTURE AND END THE DRAGGING
       ::ReleaseCapture();

        m_bDragging = FALSE;
        m_pDragImage->DragLeave(GetDesktopWindow());
        m_pDragImage->EndDrag();
        delete m_pDragImage;
            
        //GET THE WINDOW UNDER THE DROP POINT
        CPoint pt(point);
        ClientToScreen(&pt);
        m_pDropWnd = WindowFromPoint(pt);
 
 
        // Check if the drag is From Host to Trargt OR from Target to host 
        if(((m_pDropWnd->GetSafeHwnd() == m_lbx_host.GetSafeHwnd()  ) && 
             m_pDragWnd->GetSafeHwnd() == m_lbx_target.GetSafeHwnd())
             ||
		   ((m_pDropWnd->GetSafeHwnd() == m_lbx_target.GetSafeHwnd()) && 
             m_pDragWnd->GetSafeHwnd() == m_lbx_host.GetSafeHwnd()  ))
        {
			TransferFiles();
        }

       

        //DROP THE ITEM ON THE LIST
       //   if( m_pDropWnd->IsKindOf(RUNTIME_CLASS(CListCtrl)) )
       //     DropItemOnList();
    }
	CPropertyPage::OnLButtonUp(nFlags, point);
}

void CFileTransfer::TransferFiles(void)
{

    HFSExplorer* pHFSExp_Src = NULL;  // Source Explorer
    HFSExplorer* pHFSExp_Dest = NULL;  // Destination Explorer

    CString srcPath;       // Source path
    CString destPath;      // Destination Path



    // Find Source & destination HFSExplorers
    if ((m_pDragWnd->GetSafeHwnd() == m_HFSExp_host.pList->GetSafeHwnd()) &&
        (m_pDropWnd->GetSafeHwnd() == m_HFSExp_Target.pList->GetSafeHwnd()))
    {
        pHFSExp_Dest = &m_HFSExp_Target;
        pHFSExp_Src = &m_HFSExp_host;
        // MessageBox("Tranfer file from Host to Target.", "Harmonizer",MB_ICONINFORMATION | MB_OK);
    }else 
    if((m_pDragWnd->GetSafeHwnd() == m_HFSExp_Target.pList->GetSafeHwnd()) &&
       (m_pDropWnd->GetSafeHwnd() == m_HFSExp_host.pList->GetSafeHwnd()))
    {
        pHFSExp_Dest = &m_HFSExp_host;
        pHFSExp_Src = &m_HFSExp_Target;
        // MessageBox("Tranfer file from Target to Host.", "Harmonizer",MB_ICONINFORMATION | MB_OK);

    }
    else
    {
        MessageBox("Help, Something went wrong.", "Error",MB_ICONERROR | MB_OK);
        return;

    }

    // Set Paths
    

    HTREEITEM DestSelectedItem = pHFSExp_Dest->pTree->GetSelectedItem();
    destPath = getTreePath(pHFSExp_Dest->pTree,DestSelectedItem);

    HTREEITEM SrcSelectedItem = pHFSExp_Src->pTree->GetSelectedItem();
    srcPath = getTreePath(pHFSExp_Src->pTree,SrcSelectedItem);

    CString fileName = pHFSExp_Src->pList->GetItemText(m_nDragIndex,0);

    CString msg;
    msg = "Do you want to copy \""+fileName+"\"\nFrom: "+srcPath+"\nTo:    "+destPath;
    //destPath += pHFSExp_Dest->pList->GetItemText(m_nDropIndex,0);

    if(MessageBox(msg, "Harmonizer",MB_ICONQUESTION | MB_YESNO) == IDNO)
    return;

	if (m_Copy_Running == TRUE)
	{
		if(MessageBox("Copy Failed\n\nCan't copy two items at a time...", "Harmonizer",MB_ICONEXCLAMATION ) == IDOK)
		return;
	}

 
     // Set Copy Data
    m_Copy_pHFSExp_Src  = pHFSExp_Src;
    m_Copy_pHFSExp_Dest = pHFSExp_Dest;
    m_Copy_srcPath      = srcPath;
    m_Copy_destPath     = destPath;
    m_Copy_fileName     = fileName;     

    // Get the data from the selcted item
	m_Copy_ItemData = pHFSExp_Src->pList->GetItemData(m_nDragIndex);


     // Popup Transfer window
     HANDLE han=CreateThread(NULL, 0,(LPTHREAD_START_ROUTINE)CopyTask,(void*)this,0,NULL);
	 SetThreadPriority(han,THREAD_PRIORITY_BELOW_NORMAL);
     CloseHandle(han);

}

DWORD WINAPI CopyTask( LPVOID lpParam ) 
{
    CFileTransfer* pCFileTransfer = (CFileTransfer*)lpParam;

    // set global stopping flag 
    pCFileTransfer->m_Copy_Stop     = FALSE;

	/* Signal to Object - End Start */
	pCFileTransfer->m_Copy_Running  = TRUE;

    if (pCFileTransfer->m_Copy_ItemData & XH_LCIT_FILE)
	{
        // Copy File
        pCFileTransfer->CopyFile(pCFileTransfer->m_Copy_pHFSExp_Src,
                                 pCFileTransfer->m_Copy_srcPath,
                                 pCFileTransfer->m_Copy_pHFSExp_Dest,
                                 pCFileTransfer->m_Copy_destPath,
                                 pCFileTransfer->m_Copy_fileName);
       
    }

    if (pCFileTransfer->m_Copy_ItemData & XH_LCIT_FOLDER)
	{
        // Copy Directory
        pCFileTransfer->CopyDir(pCFileTransfer->m_Copy_pHFSExp_Src,
                                pCFileTransfer->m_Copy_srcPath,
                                pCFileTransfer->m_Copy_pHFSExp_Dest,
                                pCFileTransfer->m_Copy_destPath,
                                pCFileTransfer->m_Copy_fileName);
       
    }
    
    // Get current path on the Target Tree,
    // (The Target tree path may change by the user, in the Copy process)
    CTreeCtrl *pTreeCtrl = pCFileTransfer->m_Copy_pHFSExp_Dest->pTree;
    HTREEITEM hTreeItem  = pTreeCtrl->GetSelectedItem();
    CString Path = pCFileTransfer->getTreePath(pTreeCtrl,hTreeItem);

    // we want to refresh target listView only if the target path hasn't change
    if (Path == pCFileTransfer->m_Copy_destPath)
    {
        pCFileTransfer->RefreshTree(pCFileTransfer->m_Copy_pHFSExp_Dest,hTreeItem,TRUE);

    }

	/* Signal to Object - End Copy */
	pCFileTransfer->m_Copy_Running  = FALSE;
	
    return 0;

}

int CFileTransfer::CopyFile(HFSExplorer *pHFSExp_Src,CString srcPath,HFSExplorer *pHFSExp_Dest,CString destPath,CString fileName)
{

    XExpBaseFS *pSrc  = pHFSExp_Src->pXExplorerFS;
    XExpBaseFS *pDest = pHFSExp_Dest->pXExplorerFS;
	CString  msg;

    int fHandleSrc  = -1;
    int fHandleDest = -1;

    unsigned int in_size;
	unsigned int in_size_max;
    unsigned int out_size;
	

    char CopyBuff[COPY_BUFFER_SIZE_MAX];
        
    int LoopRunnig = 1;
    int status = 0;

    xFileInfo xfInfo;
    INT64 copySize;
	INT64 fileSize;

	if ((pHFSExp_Src->ftType  == FT_OVER_COM_XTVFS) ||
		(pHFSExp_Dest->ftType == FT_OVER_COM_XTVFS))
		in_size_max = COPY_BUFFER_SIZE_SMALL;
	else
		in_size_max = COPY_BUFFER_SIZE_MAX;

    // Get source file size
    status = pSrc->GetFileInfo((LPCTSTR)(srcPath+fileName),&xfInfo);
    if (status == XEXP_ERROR)
    {
        LoopRunnig = 0;
    }

    fileSize = xfInfo.fsHigh;
    fileSize = fileSize << 32; 
    fileSize += xfInfo.fsLow;

        
    // open source file
    status = pSrc->Open((LPCTSTR)(srcPath+fileName),0,((void**)&fHandleSrc));
    if (status == XEXP_ERROR)
    {
		msg = "Fail to open: " + srcPath + fileName;
		MessageBox((LPCTSTR)msg,"XApp Low");
        LoopRunnig = 0;
    }


    // create destination file
    status = pDest->Create((LPCTSTR)(destPath+fileName),0,((void**)&fHandleDest));
    if (status == XEXP_ERROR)
    {
		msg = "Fail to create: " + destPath + fileName;
		MessageBox((LPCTSTR)msg,"XApp Low");
        LoopRunnig = 0;
    }

    // open Progress bar
    OpenProgressBar(fileSize,fileName);
    

	TRACE("Start Copy %s (%s)\n",fileName,int64_toString(fileSize));
    
	copySize = 0;
    
	if(fileSize != INT64(0)) // Alex: dont try to read files of size 0
	{
	// Main copy loop
    while ((LoopRunnig == 1) && (m_Copy_Stop == FALSE))
    {
        // Set number of bytes to read
        in_size = in_size_max;
		if (in_size > (fileSize - copySize))
			in_size = fileSize - copySize;

		if (in_size == 0)
		{
			LoopRunnig = 0;  //Exit loop
			TRACE("finished");
            break;

		}

        // Read buffer
        status = pSrc->Read((void*)fHandleSrc,CopyBuff,in_size,&out_size);
        if ((status == XEXP_ERROR) || (out_size == 0))
        {
            // Error or EOF
            LoopRunnig = 0;  //Exit loop
			TRACE("Read failed: status(%d),out_size(%d)\n",status,out_size);
            break;
        }

        // Set number of bytes to write
        in_size = out_size;

        // write buffer
        status = pDest->Write((void*)fHandleDest,CopyBuff,in_size,&out_size);
        if ((status == XEXP_ERROR) || (out_size != in_size))
        {
            // Error
            LoopRunnig = 0;  //Exit loop
			TRACE("Write failed: status(%d), in_size(%d),out_size(%d)\n",status,in_size,out_size);
            break;
        }

        copySize += out_size;

        // update Progress bar
        UpdateProgressBar(copySize);
		} // end while
	} // end if

    // Close Src file
    if (fHandleSrc != -1)
        pSrc->Close((void*)fHandleSrc);

    // Close Dest file
    if (fHandleDest != -1)
        pDest->Close((void*)fHandleDest);

     // close Progress bar
    CloseProgressBar();

	m_Copy_Running  = FALSE;
	// Check if all data were transferred - I other worf "If the Copy succeed"
	if ((fileSize != copySize))
	{
		msg.Format("Copy Failed - Not all files were copied fully. \nTotal Transfer: (%s/%s)",int64_toString(copySize),int64_toString(fileSize));
		MessageBox((LPCTSTR)msg,"XApp Low");
		return 1;
	}

	TRACE("End Copy\n");

    return 0;

}

int CFileTransfer::CopyDir(HFSExplorer *pHFSExp_Src,CString srcPath,HFSExplorer *pHFSExp_Dest,CString destPath,CString fileName)
{
    BOOL bWorking;
    xFileInfo xfInfo;          // File information
	CString  msg;


    // new path name
    CString newDestPath = destPath + fileName+"\\";
    CString newSrcPath  = srcPath + fileName+"\\";
    CString newFileName; 

    // create the dir on Destination
    if (pHFSExp_Dest->pXExplorerFS->MkDir(newDestPath) == XEXP_ERROR)
    {
        // Dir already exist - Error (or other error)
		msg = "Fail to create folder on destination:\n" + newDestPath + "\nPlease Delete this folder from destination\n\nPress OK to Continue";
		MessageBox((LPCTSTR)msg,"XApp Low");
        return 0;
    }

    // Get first file. if the path do not exist this function return 0
    if (pHFSExp_Src->pXExplorerFS->GetFirst((LPCTSTR)(newSrcPath+"*.*"),&xfInfo) == XEXP_ERROR)
    {
        bWorking = 0;
    }
    else
    {
        bWorking = 1;
    }


	while ((bWorking) && (m_Copy_Stop == FALSE))
	{
		// we get Null, on the last file
		bWorking = pHFSExp_Src->pXExplorerFS->GetNextFile(&xfInfo);

		// Set file name
		newFileName = xfInfo.szFileName;

		// File - Copy file
		if (xfInfo.xfType==XF_TYPE_FILE)
		{
            CopyFile(pHFSExp_Src,newSrcPath,pHFSExp_Dest,newDestPath,newFileName);
        }

        // Directory - Recursive!!! (call my self)
        if (xfInfo.xfType==XF_TYPE_FOLDER)
		{
            CopyDir(pHFSExp_Src,newSrcPath,pHFSExp_Dest,newDestPath,newFileName);
        }
	}

	// must call to close session
	pHFSExp_Src->pXExplorerFS->GetDone(&xfInfo);

    return 0;
}








void CFileTransfer::OnKeydownListTarget(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_KEYDOWN* pLVKeyDow = (LV_KEYDOWN*)pNMHDR;
	// TODO: Add your control notification handler code here
    
     OnKeydownList(&m_HFSExp_Target,pLVKeyDow); 

 	*pResult = 0;
}


void CFileTransfer::OnKeydownListHost(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_KEYDOWN* pLVKeyDow = (LV_KEYDOWN*)pNMHDR;
	// TODO: Add your control notification handler code here
    
    OnKeydownList(&m_HFSExp_host,pLVKeyDow);
	
	*pResult = 0;
}



void CFileTransfer::OnKeydownList(HFSExplorer* pHFSExp,LV_KEYDOWN* pLVKeyDow) 
{
    CListCtrl *pListCtrl = pHFSExp->pList;
    CString    FileName;
    CString    Path;
    CString    Message;
    int status = 0;
    int i = VK_DELETE;
    int nItem = 0;

    // delete
	if(pLVKeyDow->flags==339)
    //if(pLVKeyDow->flags == VK_DELETE)
	{
        // Get the selected item
        nItem = (int)pListCtrl->GetFirstSelectedItemPosition()-1;

        // Get file name    
        FileName = pListCtrl->GetItemText(nItem,0);


        // Get the path
        Path = getTreePath(pHFSExp->pTree,pHFSExp->pTree->GetSelectedItem());

        // popup box - to verify delete
		Message = "Do you want to delete the target file "+FileName+" ?";
		if(MessageBox((LPCTSTR)Message,"Transfering Data!", MB_ICONQUESTION | MB_YESNO) == IDNO)
			return;

        // is dir of file
        if (pListCtrl->GetItemData(nItem)&XH_LCIT_FOLDER)
        {
            // delete folder
            status = pHFSExp->pXExplorerFS->RmDir((LPCTSTR)(Path+FileName));
            if (status == XEXP_ERROR)
            {
                // Fail to delete
                MessageBox("Failed to delete","XApp Low");
                return;
            }
        }
        else
        {
            // delete file 
            status = pHFSExp->pXExplorerFS->Delete((LPCTSTR)(Path+FileName));
            if (status == XEXP_ERROR)
            {
                // Fail to delete
                MessageBox("Failed to delete","XApp Low");
                return;
            }
        }
        // Refresh The Tree view
        RefreshTree(pHFSExp,pHFSExp->pTree->GetSelectedItem(),TRUE);

	}

}







void CFileTransfer::OnMenuCreate() 
{
	// TODO: Add your command handler code here
	
}

void CFileTransfer::OnMenuDelete() 
{
	// TODO: Add your command handler code here
	
}

void CFileTransfer::OnMenuRename() 
{
	// TODO: Add your command handler code here
	
}

void CFileTransfer::OnMenuProperties() 
{
	// TODO: Add your command handler code here
	
}

void CFileTransfer::OnRclickListTarget(NMHDR* pNMHDR, LRESULT* pResult) 
{

//	SetCapture();
	*pResult = 0;
}



void CFileTransfer::OnRButtonUp(UINT nFlags, CPoint point) 
{
	// TODO: Add your message handler code here and/or call default
	CPoint pt(point);
    ClientToScreen(&pt);
		

	CMenu menu;
	CMenu *pop_menu;

	 
   
	
	menu.LoadMenu(IDR_MENU_FILES);
	pop_menu=menu.GetSubMenu(0);
	
	

    CWnd *m_pRightClickedWnd = WindowFromPoint(pt);
        
	if(m_pRightClickedWnd->GetSafeHwnd()==m_lbx_target.GetSafeHwnd())
	{
		if (m_lbx_target.GetFirstSelectedItemPosition()== NULL) 
			pop_menu->ModifyMenu(ID_MENU_DELETE,MF_GRAYED/*,ID_MENU_CUT,"C&ut"*/);
		pop_menu->TrackPopupMenu(TPM_LEFTBUTTON,pt.x,pt.y,this);
	}


	ReleaseCapture();
	CPropertyPage::OnRButtonUp(nFlags, point);
}





void CFileTransfer::OnCaptureChanged(CWnd *pWnd) 
{
	// TODO: Add your message handler code here
	if(m_lbx_target.GetSafeHwnd()==pWnd->GetSafeHwnd())
		SetCapture();
	CPropertyPage::OnCaptureChanged(pWnd);
}




int getXI64DecStr(const XI64 *origin64,char *p_res_str)
{
	XI64 tmp_div64,tmp_div_res64,tmp_div_res_x10_64,tmp_sub64,ten64;
	unsigned long low_word,ten=10;
	long hi_word,zero=0,i=0,flag=0,j;
	char stack[20];
	memset(stack,'0',20);
	XI64SetLong(&ten64, zero, ten);
	XI64Set(&tmp_div64, (XI64*)origin64); 
/*	if(XI64Equal0(&tmp_div64)==XTRUE)
	{
		strcpy(p_res_str,"0");
		return X_OK;
	}*/
	while(!flag)
	{	
		XI64Div(&tmp_div_res64, &tmp_div64, &ten64); /* *presult = *porigin / *poffset */
		XI64Mul(&tmp_div_res_x10_64, &tmp_div_res64, &ten64); /* *presult = *porigin * (*poffset) */
		XI64Sub(&tmp_sub64, &tmp_div64, &tmp_div_res_x10_64); /* *presult = *porigin - *poffset */
		XI64GetLong(&tmp_sub64, &hi_word, &low_word);
		stack[i]=(char)low_word+'0';
		if(XI64Equal0(&tmp_div_res64)==XTRUE)
			flag=1;
		else
			XI64Set(&tmp_div64, &tmp_div_res64);
		i++;
	}
	for(j=0;j<i;j++)
		p_res_str[j]=stack[i-j-1];
	p_res_str[i]=NULL;
	return X_OK;
}




void XtvFsPC_Clbk_Func(unsigned long func_id,void *data,unsigned long length)
{
	unsigned long low32  = 0;
	long          High32 = 0;
	INT64         size   = 0;

	// Get low size and high size from data
	if (data != NULL)
	{
		XI64GetLong((XI64*)data, &High32, &low32);
	}

	// Convert XI64 to INT64
    size =  High32;
	size =  size<<32;
	size += low32; 
	
	switch(func_id)
	{

    // new messages
	case RESET_PROGRESS_BAR:
		stat_file_trans_obj->OpenProgressBar(size,"");
		break;
	case UPDATE_PROGRESS_BAR:
		stat_file_trans_obj->UpdateProgressBar(size);
		break;
	case CLOSE_PROGRESS_BAR:
		stat_file_trans_obj->CloseProgressBar();
		break;

	}	
}




void CFileTransfer::OnChkSwapEn() 
{
	// TODO: Add your control notification handler code here
	UpdateData();
	setSSwapEndianValue((int)(1-m_chk_swap_endians));
	if(m_chk_swap_endians)
//		WritePrivateProfileString("File Transfer","DontSwapEndians","Dont","Harmonizer.ini");
		CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_FILE_TRANSF_DONT_SWAP_ENDIANS,"DONT", TRUE);
	else
//		WritePrivateProfileString("File Transfer","DontSwapEndians","Swap","Harmonizer.ini");
		CHarmRegistry::SetValue(CHarmRegistry::HARM_KEY_FILE_TRANSF_DONT_SWAP_ENDIANS,"SWAP", TRUE);
}



CString CFileTransfer::int64_toString(INT64 size)
{

	CString outStr;
	//unsigned int res_high;
	unsigned int hundred  = 0;
	unsigned int thousand = 0;
	unsigned int million  = 0;
	unsigned int billion  = 0;


	hundred  = size%1000;
	
	size     = size/1000;
	thousand = size%1000;
	
	size     = size/1000;
	million	 = size%1000;
	
	size     = size/1000;
	billion  = size%1000;
	
	
	if (billion == 0)
		if (million == 0)
			if (thousand == 0)
				outStr.Format("%u",hundred);
			else
				outStr.Format("%u,%0.3u",thousand,hundred);
		else
			outStr.Format("%u,%0.3u,%0.3u",million,thousand,hundred);
	else
		outStr.Format("%u,%0.3u,%0.3u,%0.3u",billion,million,thousand,hundred);

	return outStr;
}



void CFileTransfer::OpenProgressBar(INT64 MaxSize,CString FileName)
{
	// Reset Progress Bar
	char txt[100];

	m_ProgressBarSize = MaxSize;

	m_progress_trans.ShowWindow(SW_SHOW);
	m_stat_progress.ShowWindow(SW_SHOW);
    m_stat_progress_text.ShowWindow(SW_SHOW);
    m_btnStopCopy.ShowWindow(SW_SHOW);

	
	m_progress_trans.SetPos(0);
	
	sprintf(txt,"0 of %s",int64_toString(m_ProgressBarSize));
	m_stat_progress.SetWindowText(txt);

    m_stat_progress_text.SetWindowText((LPCTSTR)FileName);
	
	return;
}



void CFileTransfer::UpdateProgressBar(INT64 size)
{

	char txt[100];

	
	m_progress_trans.SetPos((size*100)/m_ProgressBarSize);
	
	
	sprintf(txt,"%s of %s",int64_toString(size),int64_toString(m_ProgressBarSize));
	m_stat_progress.SetWindowText(txt);

	return;
}


void CFileTransfer::CloseProgressBar()
{

//	char txt[100];
		
	m_progress_trans.ShowWindow(SW_HIDE);
	m_stat_progress.ShowWindow(SW_HIDE);
    m_stat_progress_text.ShowWindow(SW_HIDE);
    m_btnStopCopy.ShowWindow(SW_HIDE);

	return;
}



void CFileTransfer::RefreshTree(HFSExplorer *pHFSExp, HTREEITEM hItem, bool updateListView)
{
	CString Path;
	CString fileName;
	CString fullPath;
	HTREEITEM hChildItem;
	int iIcon;
	int iData;
	BOOL bWorking;
	int i;
	xFileInfo xfInfo;
	SHFILEINFO    sfi;

	if (m_DisableTreeSelect == true)
        return;

    // Check if we have a FS?
    if (pHFSExp->pXExplorerFS == NULL)
        return;

    if (updateListView == true)
    {
        // remove all children from ListCtrl
	    pHFSExp->pList->DeleteAllItems();
    }
		
	// remove all children from TreeCtrl
	hChildItem = hItem;
    m_DisableTreeSelect = true;
	while(hChildItem=pHFSExp->pTree->GetChildItem(hItem))
	{
		pHFSExp->pTree->DeleteItem(hChildItem);
	}
    m_DisableTreeSelect = false;

	// Get the directory path
	Path = getTreePath(pHFSExp->pTree,hItem);

	
	// Get first file. if the path do not exist this function return 0
    if (pHFSExp->pXExplorerFS->GetFirst((LPCTSTR)(Path+"*.*"),&xfInfo) == XEXP_ERROR)
    {
        bWorking = 0;
    }
    else
    {
        bWorking = 1;
    }

    // if this path exist
    if (/*(bWorking == 1)&& */ (updateListView==true))
    {
        // Update Staic path in window
        pHFSExp->pPathEditor->SetWindowText(Path);
    }


	i=0;
	while (bWorking)
	{
		// we get Null, on the last file
		bWorking = pHFSExp->pXExplorerFS->GetNextFile(&xfInfo);

		// Set file name
		fileName = xfInfo.szFileName;
		fullPath = Path+fileName;

	
		// We refresh the ListCtrl if the updateListView==1

		// insert item to ListCtrl only folders and files (if it is not "none")
		if ((updateListView==true) && (xfInfo.xfType!=XF_TYPE_NONE))
		{
            
		    // Set Icon

		    // Get index of system icon to that specific file
                //SHGetFileInfo( (LPCTSTR)fullPath.GetBuffer(100),0,&sfi,sizeof(SHFILEINFO),SHGFI_SYSICONINDEX | SHGFI_SMALLICON );
	            //SHGetFileInfo( (LPCTSTR)fullPath.GetBuffer(100),0,&sfi,sizeof(SHFILEINFO),SHGFI_SYSICONINDEX | SHGFI_SMALLICON );
		        //SHGetFileInfo( (LPCTSTR)fullPath,0,&sfi,sizeof(SHFILEINFO),SHGFI_ICON | SHGFI_SMALLICON );
                //SHGetFileInfo((LPCTSTR)fileName,FILE_ATTRIBUTE_NORMAL ,&sfi,sizeof(SHFILEINFO),SHGFI_USEFILEATTRIBUTES | SHGFI_ICON | SHGFI_SMALLICON );

                //iIcon = sfi.iIcon;
            iIcon = 3;


            // set data
		    switch (xfInfo.xfType)
		    {
		    case XF_TYPE_FOLDER:
			    iData = XH_LCIT_FOLDER;
                iIcon = m_iIconFolderClose;
			    break;
		    case XF_TYPE_FILE:
                SHGetFileInfo((LPCTSTR)fileName,FILE_ATTRIBUTE_NORMAL ,&sfi,sizeof(SHFILEINFO),SHGFI_USEFILEATTRIBUTES | SHGFI_ICON | SHGFI_SMALLICON );
                iIcon = sfi.iIcon;
			    iData = XH_LCIT_FILE;
			    break;
		    case XF_TYPE_DOTS:
			    iData = XH_LCIT_DOT;
                iIcon = 0;
			    break;
		    case XF_TYPE_NONE:
			    iData = XH_LCIT_NONE;
                iIcon = 0;
			    break;
		    default:
			    iData = XH_LCIT_NONE;
                iIcon = 0;
			    break;
		    }

            // insert the item
			i = pHFSExp->pList->InsertItem(
				LVIF_TEXT|LVIF_STATE|LVIF_IMAGE,
				i,
				fileName,
				0,
				LVIS_SELECTED|LVIS_FOCUSED|LVIF_PARAM ,
				iIcon,
				iData+i);

  
			pHFSExp->pList->SetItemData(i,iData);

		}
		
		// insert item to TreeCtrl (only if it is a folder)
		if (xfInfo.xfType==XF_TYPE_FOLDER)
		{		
			// Isert the Folder - Sorted
			pHFSExp->pTree->InsertItem(fileName,m_iIconFolderClose,m_iIconFolderOpen,hItem,TVI_SORT);
		}

	}

	// must call to close session
	pHFSExp->pXExplorerFS->GetDone(&xfInfo);

//	pHFSExp->pTree->ShowWindow(TRUE);


	if (updateListView==true)
	{
		// sort the items (folder fisrt, then files)
		pHFSExp->pList->SortItems(ListViewCompareProc,(LPARAM)(pHFSExp->pList));
		//pList->ShowWindow(1);
//		pHFSExp->pList->EnableWindow(TRUE);
	}
}




/*********************************************************************************************/
/* Old Functions */
/*********************************************************************************************/

void CFileTransfer::IncProgressBar()
{
	return;
}


void CFileTransfer::SetIRDFileSize(long filesize)
{
	return;
}

void CFileTransfer::TransferHostToTarget()
{
	return;
}



void CFileTransfer::TransferTargetToHost()
{	
	return;
}


void CFileTransfer::AddFileOrDir( char *records,int sizeofrecords)
{

}



void CFileTransfer::NumFileAndDir(char *summary)
{
	return;	
}



void CFileTransfer::CallTargetDir(char *path)
{

	return;	
}
	

void CFileTransfer::RefreshHostExplorer(char *message)
{
	return;
}


void CFileTransfer::RefreshTargetExplorer(char *message)
{
	return;
}




void CFileTransfer::OnButtonStopCopy() 
{
	// TODO: Add your control notification handler code here
    m_Copy_Stop = TRUE;
	
}

void CFileTransfer::OnHostReset() 
{
	// TODO: Add your control notification handler code here
    ChangeHFSExplorerType(&m_HFSExp_host,m_HFSExp_host.ftType,m_HFSExp_host.Param);
    return;
	
}

void CFileTransfer::OnTargetReset() 
{
	// TODO: Add your control notification handler code here
	ChangeHFSExplorerType(&m_HFSExp_Target,m_HFSExp_Target.ftType,m_HFSExp_Target.Param);
    return;
	
}

