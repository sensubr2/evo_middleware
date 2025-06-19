// ProjectConfigDlg.cpp : implementation file
//

#include "stdafx.h"
#include "EPG NVRAM Analyser.h"
#include "ProjectConfigDlg.h"
#include "EPGDataTree.h"
#include "ColumnTree.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern CEPGNVRAMAnalyserApp NvramDumpConfigData;

/////////////////////////////////////////////////////////////////////////////
// CAboutDlg dialog used for App About

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// Dialog Data
	//{{AFX_DATA(CAboutDlg)
	enum { IDD = IDD_ABOUTBOX };
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAboutDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	//{{AFX_MSG(CAboutDlg)
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
	//{{AFX_DATA_INIT(CAboutDlg)
	//}}AFX_DATA_INIT
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAboutDlg)
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
	//{{AFX_MSG_MAP(CAboutDlg)
		// No message handlers
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// ProjectConfigDlg dialog

ProjectConfigDlg::ProjectConfigDlg(CWnd* pParent /*=NULL*/)
	: CDialog(ProjectConfigDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(ProjectConfigDlg)
	//}}AFX_DATA_INIT
	// Note that LoadIcon does not require a subsequent DestroyIcon in Win32
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void ProjectConfigDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(ProjectConfigDlg)
	DDX_Control(pDX, IDC_EPG_STARTING_OFFSET, m_EPGStartingOffsetEditBox);
	DDX_Control(pDX, IDC_FILE_PATH_EDIT, m_FilePathEditBox);
	DDX_Control(pDX, IDC_FILE_BROWSE_BUTTON, m_FileBrowseButton);
	DDX_Control(pDX, IDC_PROJECT_LIST_COMBO, m_ProjectConfigComboBox);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(ProjectConfigDlg, CDialog)
	//{{AFX_MSG_MAP(ProjectConfigDlg)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_FILE_BROWSE_BUTTON, NVRAM_BrowseDumpFileLocation)
	ON_BN_CLICKED(IDC_TEXT_FILE_RADIO, NVRAM_OnTextFileRadio)
	ON_BN_CLICKED(IDC_BINARY_FILE_RADIO, NVRAM_OnBinaryFileRadio)
	ON_EN_KILLFOCUS(IDC_EPG_STARTING_OFFSET, NVRAM_EpgStartingOffset)
	ON_EN_KILLFOCUS(IDC_FILE_PATH_EDIT, NVRAM_OnKillfocusBrowseFilePath)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// ProjectConfigDlg message handlers

BOOL ProjectConfigDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		CString strAboutMenu;
		strAboutMenu.LoadString(IDS_ABOUTBOX);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon
	
	// TODO: Add extra initialization here
	// Add the available project list from specified path
	// (C:\Documents and Settings\epg_nvram_script) into combo box list.

	CFileFind ConfigFilesList;
	CString ProjectName;

	CHAR 				szExeFileName[200]= {0},
						szScriptPath[200] = {0};

	/* get current ruuning exe file path */
	GetModuleFileName(NULL, szExeFileName, sizeof(szExeFileName));
	
	ProjectName = (CString)szExeFileName;

	memcpy( szScriptPath,
		    szExeFileName,
		    ProjectName.ReverseFind('\\') );

	/* construct the XML script location path */
	ProjectName.Format\
		(_T("%s\\epg_nvram_script\\*.*"),
			szScriptPath );
	
	BOOL bWorking = ConfigFilesList.FindFile(CSTR_TO_STR(ProjectName));

	while (bWorking)
	{
	  bWorking = ConfigFilesList.FindNextFile();

	  /* 
	   * Note: The project specific configuration files are shall be accumulated under
	   * specific folder with name of that project itself. 
	   */
	  if ( ConfigFilesList.IsDirectory())
	  {
		ProjectName = ConfigFilesList.GetFileName();

		if ( ProjectName.Find(".") == -1 )	
			/* Insert into combo box list */
			m_ProjectConfigComboBox.AddString(ProjectName);
	  }
	}

	/* set the text mode as a default selected */
	CButton *pTextModeButton;
	pTextModeButton = (CButton*)GetDlgItem(IDC_TEXT_FILE_RADIO);
	pTextModeButton->SetFocus();
	pTextModeButton->SetCheck(true); 

	/* Initialise the offset edit box with zero */
	m_EPGStartingOffsetEditBox.ReplaceSel(LPCTSTR ("0"));
	
	return TRUE;  // return TRUE  unless you set the focus to a control
}

void ProjectConfigDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialog::OnSysCommand(nID, lParam);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void ProjectConfigDlg::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR ProjectConfigDlg::OnQueryDragIcon()
{
	return (HCURSOR) m_hIcon;
}

void ProjectConfigDlg::OnOK() 
{
	CString ProjectName;
	BOOLEAN bProjectSelectionStatus = FALSE;
	ULONG	ulSelectedCurIndex = CB_ERR;
	PSTR	pacSelProjectName = NULL;	
	CFileFind	ConfigFilesList;

	CHAR				szExeFileName[200]= {0},
						szScriptPath[200] = {0};

	if ( ( ulSelectedCurIndex = m_ProjectConfigComboBox.GetCurSel() ) != CB_ERR )
	{
		USHORT usProjectNameLen;

		usProjectNameLen = 	m_ProjectConfigComboBox.GetLBTextLen(\
									ulSelectedCurIndex );

		/* allocate the memory to receive the selected project name */
		pacSelProjectName = (PSTR)malloc( usProjectNameLen + 2 );

		if ( pacSelProjectName )
		{
			memset(pacSelProjectName,
				   0x00,
				   usProjectNameLen + 2 );
			
			m_ProjectConfigComboBox.GetLBText( ulSelectedCurIndex,
											   pacSelProjectName );

			NvramDumpConfigData.NVRAM_SetSelectProjectName(pacSelProjectName);
		}
	}
	// TODO: Add extra validation here

	if ( NvramDumpConfigData.NVRAM_GetNvramDumpFileHandle ( ) == NULL )
	{
		AfxMessageBox("Dump file could not be opended....Please check the Dump file",MB_OK );
	}
	else
	{
		/* Trigger the column view tree dialog  */	
		CColumnTree ObjEPGDataColumnTree;
		ObjEPGDataColumnTree.DoModal();
	}
}

void ProjectConfigDlg::NVRAM_BrowseDumpFileLocation() 
{
	FILE *pNvramDump = NULL;

	// TODO: Add your control notification handler code here
	OPENFILENAME ofnNvramDumpFilePath;       
	char szFile[MAX_LENGTH_OF_FILE_PATH_STR];       

	// Initialize OPENFILENAME
	ZeroMemory(&ofnNvramDumpFilePath, sizeof(ofnNvramDumpFilePath));
	ofnNvramDumpFilePath.lStructSize = sizeof(ofnNvramDumpFilePath);
	ofnNvramDumpFilePath.hwndOwner = NULL;
	ofnNvramDumpFilePath.lpstrFile = szFile;
	ofnNvramDumpFilePath.lpstrFile[0] = '\0';
	ofnNvramDumpFilePath.nMaxFile = sizeof(szFile);
	ofnNvramDumpFilePath.lpstrFilter = "All\0*.*\0Text\0*.TXT\0";
	ofnNvramDumpFilePath.nFilterIndex = 1;
	ofnNvramDumpFilePath.lpstrFileTitle = NULL;
	ofnNvramDumpFilePath.nMaxFileTitle = 0;
	ofnNvramDumpFilePath.lpstrInitialDir = NULL;
	ofnNvramDumpFilePath.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

	// Display the Open dialog box. 
	if (GetOpenFileName(&ofnNvramDumpFilePath)==TRUE)
	{
		// Delete all of the text.
		m_FilePathEditBox.SetSel(0, -1);
		m_FilePathEditBox.Clear();
		m_FilePathEditBox.ReplaceSel(ofnNvramDumpFilePath.lpstrFile);

		if ( pNvramDump = fopen(ofnNvramDumpFilePath.lpstrFile,"r") )
		{
			NvramDumpConfigData.NVRAM_SetNvramDumpFileHandle( pNvramDump );
		}
	}	
}

void ProjectConfigDlg::NVRAM_OnTextFileRadio() 
{
	// TODO: Add your control notification handler code here
	NvramDumpConfigData.NVRAM_SetNvramFileFormat (TEXT_FILE);
}

void ProjectConfigDlg::NVRAM_OnBinaryFileRadio() 
{
	// TODO: Add your control notification handler code here
	NvramDumpConfigData.NVRAM_SetNvramFileFormat (BINARY_FILE);
}

void ProjectConfigDlg::NVRAM_EpgStartingOffset() 
{
	// TODO: Add your control notification handler code here
	LPTSTR	pacEditBoxBuffer = NULL;

	pacEditBoxBuffer = (LPTSTR)malloc(MAX_DIGIT_SUPPORT_FOR_EPG_OFFSET + 2);
	
	if ( pacEditBoxBuffer )
	{
		m_EPGStartingOffsetEditBox.GetLine(\
					0,
					pacEditBoxBuffer,
					MAX_DIGIT_SUPPORT_FOR_EPG_OFFSET );

		NvramDumpConfigData.NVRAM_SetEPGNvramDataOffset ( atoi(pacEditBoxBuffer) );
		free(pacEditBoxBuffer);
	}
}

void ProjectConfigDlg::NVRAM_OnKillfocusBrowseFilePath() 
{
	// TODO: Add your control notification handler code here
	
}

