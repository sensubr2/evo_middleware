#if !defined(AFX_FILETRANSFER_H__A57FC369_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_)
#define AFX_FILETRANSFER_H__A57FC369_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_
#ifndef _FILE_TRANSFER_H_INC
#define _FILE_TRANSFER_H_INC

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// FileTransfer.h : header file
//
#include "XExpPcWinFS.h"
#include "XTVFSAPI.h"
#include "enteredit.h"

/*void setViaComPort(BOOL val);
const BOOL getViaComPort();
void setViaParallelPort(BOOL val);
const BOOL getViaParallelPort();*/

// FT - File Transfer types - old
typedef enum{
	FILE_TRANSFER_OVER_IP		=	0,
	FILE_TRANSFER_OVER_COM		=	1,
	FILE_TRANSFER_OVER_HI_SPEED	=	2,
	FILE_TRANSFER_DISK2DISK		=	3
}FILE_TRANSFER_PIPE;

// FT - File System types - new
typedef enum{
  FT_NONE                = 0,
  FT_LOCAL_WIN32         = 1,   
  FT_LOCAL_XTVFS         = 2,
  FT_OVER_COM_XTVFS      = 3,
  FT_OVER_IP_XTVFS       = 4,
  FT_OVER_HI_SPEED_XTVFS = 5
}FILE_SYSTEM_TYPE;


void setFileTransferPipe(FILE_TRANSFER_PIPE file_transfer_pipe);
FILE_TRANSFER_PIPE getFileTransferPipe();

void setXtvFsPCInitialized(BOOL _isXtvFsPCInitialized);
BOOL getXtvFsPCInitialized();

void setTargetDriveNum(int _target_drive_num);
int getTargetDriveNum();

void setComPortSendDelay(unsigned int _com_port_send_delay);
unsigned int getComPortSendDelay();


int getXI64DecStr(const XI64 *origin64,char *p_res_str);

/////////////////////////////////////////////////////////////////////////////
// CFileTransfer dialog

class CFileTransfer : public CPropertyPage,public FileManipulating
{
	DECLARE_DYNCREATE(CFileTransfer)

// Construction
public:
	CFileTransfer();
	~CFileTransfer();

// Dialog Data
	//{{AFX_DATA(CFileTransfer)
	enum { IDD = IDD_DLG_FILETRANSFER };
	CStatic	m_stat_progress_text;
	CButton	m_btnStopCopy;
	CStatic	m_status_target;
	CStatic	m_status_host;
	CEnterEdit	m_edit_target_path;
	CEnterEdit	m_edit_host_path;
	CListCtrl	m_lbx_target;
	CListCtrl	m_lbx_host;
	CTreeCtrl	m_tree_target;
	CTreeCtrl	m_tree_host;
	CString	m_statxt_target;
	CString	m_statxt_host;
	CString	m_stat_target_path;
	CString	m_stat_host_path;
	CStatic	m_stat_progress;
	CProgressCtrl	m_progress_trans;
	BOOL	m_chk_swap_endians;
	//}}AFX_DATA

private:


// Harmonizer File System Explorer
typedef	struct _HFSExplorer
{
	CTreeCtrl*  pTree;			// pointer to Tree View
	CListCtrl*  pList;          // pointer to List View
	CEnterEdit* pPathEditor;    // pointer to Path Editor
	CStatic*    pStatusBar;     // pointer static path
	XExpBaseFS* pXExplorerFS;   // poiner to base
	FILE_SYSTEM_TYPE         ftType;         // File Trasfer type (FAT32/XTVFS)
	void*       Param;          // For OpenConnection
}HFSExplorer;


	HFSExplorer m_HFSExp_host;		// HFSE to host
	HFSExplorer m_HFSExp_Target;    // HFSE to target

	CFileFind filesHost;

	CImageList ilExplorer;
	HTREEITEM gTarget_hItem;
	HTREEITEM gHosthItem;

	int m_host_fs_type;
    int m_target_fs_type;

	unsigned long fileLength;
	unsigned long bytesRead;

	int gIsTargetAvailable;

    
    bool m_DisableTreeSelect;

	int m_iIconFolderOpen;
	int m_iIconFolderClose;
	int m_iIconDrive;

	//int gCursorCopy;

	CImageList* m_pDragImage;
    BOOL m_bDragging;
    int m_nDragIndex;
    int m_nDropIndex;
    CWnd* m_pDropWnd;
    CWnd* m_pDragWnd;
    CPoint m_ptDropPoint;
	CImageList m_cimagelist;
	CFileFind m_pc_file_finder;
	xtvfsStatusObject m_xtvfxStatObj;
    

	INT64 m_ProgressBarSize;

	//BOOL m_HostDragging;
	//BOOL m_TargetDragging;
    //CListCtrl *m_pSrcListCtrl;
	
	void TransferTargetToHost();
	void TransferHostToTarget();

	UINT timerID;

	void SetHostDrives();
	//int ScanPath(char path[50]);

	virtual void AddFileOrDir(char *records,int sizeofrecords);
	virtual void NumFileAndDir(char *summary);
	//virtual void SendServerIP(unsigned char ip_1,unsigned char ip_2,unsigned char ip_3,unsigned char ip_4){};
	virtual void SetIRDFileSize(long filesize);
	virtual void IncProgressBar();


	CString int64_toString(INT64 size);

	void CallTargetDir(char *path);
    void TransferFiles(void);

	void FileTraDisk2Disk_ShowDrives();
	void FileTraDisk2Disk_ShowDir(char *path);

	void OnMenuCreate();
	void OnMenuDelete();
	void OnMenuRename();
	void OnMenuProperties();

	void OnDblclkList     (HFSExplorer* pHFSExp,NM_LISTVIEW* pNMListView);
    void OnItemchangedList(HFSExplorer* pHFSExp,NM_LISTVIEW* pNMListView);
	void OnSelchangedTree (HFSExplorer* pHFSExp,HTREEITEM hItem);
    void OnKeydownList    (HFSExplorer* pHFSExp,LV_KEYDOWN* pLVKeyDow); 

    



   
	BOOL GetFirst   (int tfType,CString Path);
    BOOL GetNextFile(int tfType,CString Path,CString *fileName,int *icon, int *data);
    BOOL GetDone    (int tfType);



public:

	// Temp
	XExpBaseFS* pPCWinExplorer;

	int IsIPConnected;

    // Copy Task Info
    HFSExplorer *m_Copy_pHFSExp_Src;
    HFSExplorer *m_Copy_pHFSExp_Dest;
    CString      m_Copy_srcPath;
    CString      m_Copy_destPath;
    CString      m_Copy_fileName;
    int          m_Copy_ItemData;
    BOOL         m_Copy_Stop;
	BOOL         m_Copy_Running;


	void ChangeHFSExplorerType(HFSExplorer* pHFSExp,FILE_SYSTEM_TYPE FSystemType,void *Param = NULL);

	virtual void RefreshHostExplorer(char *message);
	virtual void RefreshTargetExplorer(char *message);
	//void RefreshTree(int hTree,HTREEITEM hItem);
//	void RefreshExplorer(int hExplorer, HTREEITEM hItem);
	void RefreshTree(HFSExplorer *pHFSExp, HTREEITEM hItem, bool updateListView);
    int  CopyFile    (HFSExplorer *pHFSExp_Src,CString srcPath,HFSExplorer *pHFSExp_Dest,CString destPath,CString fileName);
    int  CopyDir     (HFSExplorer *pHFSExp_Src,CString srcPath,HFSExplorer *pHFSExp_Dest,CString destPath,CString fileName);


    CString   getTreePath(const CTreeCtrl* pTree, HTREEITEM hItem);
	HTREEITEM getTreeItem(HFSExplorer* pHFSExp,CString Path,HTREEITEM hRootItem);

    void ChangeHFSExplorerType_target(FILE_SYSTEM_TYPE FSystemType,void *Param = NULL);
    void ChangeHFSExplorerType_host(FILE_SYSTEM_TYPE FSystemType,void *Param = NULL);

	void OpenProgressBar  (INT64 MaxSize,CString FileName);
    void UpdateProgressBar(INT64 size);
    void CloseProgressBar ();

	// ListView CALLBACK function for sorting the items in the list view
	static int CALLBACK ListViewCompareProc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);


// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CFileTransfer)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	// Generated message map functions
	afx_msg LRESULT OnEditComplete(WPARAM, LPARAM);
	//{{AFX_MSG(CFileTransfer)
	virtual BOOL OnInitDialog();
	afx_msg void OnSelchangedTreeHost(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSelchangedTreeTarget(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg void OnItemchangedListHost(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnBegindragList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnItemchangedListTarget(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnKeydownListTarget(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnRclickListTarget(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnCaptureChanged(CWnd *pWnd);
	afx_msg void OnChkSwapEn();
	afx_msg void OnDblclkListHost(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDblclkListTarget(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDeleteallitemsListHost(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDeleteallitemsListTarget(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnKeydownListHost(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnButtonStopCopy();
	afx_msg void OnHostReset();
	afx_msg void OnTargetReset();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

enum
{
	START_TRANSFERRING	=			0x1000,
	LAST_CHUNK			=			0x2000,
	ERROR_TRANSFERRING	=			0x4000,
	FILE_CLOSED			=			0x8000
};

#endif

#endif // !defined(AFX_FILETRANSFER_H__A57FC369_34B4_11D5_B9A8_00D0B7172C57__INCLUDED_)
