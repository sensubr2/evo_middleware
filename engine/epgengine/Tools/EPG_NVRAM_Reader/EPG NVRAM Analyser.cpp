// EPG NVRAM Analyser.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"
#include "EPG NVRAM Analyser.h"
#include "ProjectConfigDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CEPGNVRAMAnalyserApp

BEGIN_MESSAGE_MAP(CEPGNVRAMAnalyserApp, CWinApp)
	//{{AFX_MSG_MAP(CEPGNVRAMAnalyserApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CEPGNVRAMAnalyserApp construction

CEPGNVRAMAnalyserApp::CEPGNVRAMAnalyserApp()
{

	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
	pacConfigProjectName		= NULL;
	EpgNvramDateoffset 			= 0;
	NvramDumpFileFormat			= TEXT_FILE;
	fpDumpFileHandle			= NULL;
	fpNvramOutputFileHandling	= NULL;	
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CEPGNVRAMAnalyserApp object

//CEPGNVRAMAnalyserApp theApp;

CEPGNVRAMAnalyserApp NvramDumpConfigData;
 
/////////////////////////////////////////////////////////////////////////////
// CEPGNVRAMAnalyserApp initialization

BOOL CEPGNVRAMAnalyserApp::InitInstance()
{
	AfxEnableControlContainer();

	// Standard initialization
	// If you are not using these features and wish to reduce the size
	//  of your final executable, you should remove from the following
	//  the specific initialization routines you do not need.

#ifdef _AFXDLL
	Enable3dControls();			// Call this when using MFC in a shared DLL
#else
	Enable3dControlsStatic();	// Call this when linking to MFC statically
#endif

	ProjectConfigDlg dlg;
	m_pMainWnd = &dlg;
	int nResponse = dlg.DoModal();
	if (nResponse == IDOK)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with OK
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with Cancel
	}

	// Since the dialog has been closed, return FALSE so that we exit the
	//  application, rather than start the application's message pump.
	return FALSE;
}

PSTR CEPGNVRAMAnalyserApp::NVRAM_GetSelectProjectName(void)
{
	return pacConfigProjectName;
}

void CEPGNVRAMAnalyserApp::NVRAM_SetSelectProjectName(PSTR pacSelectedProjectName )
{
	if ( pacSelectedProjectName )
	{
		if ( pacConfigProjectName )
		{
			free(pacConfigProjectName);
		}
		pacConfigProjectName = pacSelectedProjectName;
	}
}

void CEPGNVRAMAnalyserApp::NVRAM_SetEPGNvramDataOffset(USHORT usEPGDataOffset )
{
	EpgNvramDateoffset = usEPGDataOffset;
}

USHORT CEPGNVRAMAnalyserApp::NVRAM_GetEPGNvramDataOffset (void)
{
	return EpgNvramDateoffset;
}

void CEPGNVRAMAnalyserApp::NVRAM_SetNvramFileFormat( FILE_MODE enFileFormat )
{
	NvramDumpFileFormat = enFileFormat;
}

FILE_MODE CEPGNVRAMAnalyserApp::NVRAM_GetNvramFileFormat (void)
{
	return NvramDumpFileFormat;
}

void CEPGNVRAMAnalyserApp::NVRAM_SetNvramDumpFileHandle( FILE* fpLocDumpFileHandle )
{
	fpDumpFileHandle = fpLocDumpFileHandle;
}

FILE* CEPGNVRAMAnalyserApp::NVRAM_GetNvramDumpFileHandle (void)
{
	return fpDumpFileHandle;
}

void CEPGNVRAMAnalyserApp::NVRAM_SetNvramOutputFileHandle( FILE* fpLocOutputFileHandle )
{
	fpNvramOutputFileHandling = fpLocOutputFileHandle;
}

FILE* CEPGNVRAMAnalyserApp::NVRAM_GetNvramOutputFileHandle (void)
{
	return fpNvramOutputFileHandling;
}

BOOLEAN ConvertHexStringToInteger( CHAR *value,
										ULONG *pulResultValue )
{
  struct CHexMap
  {
    CHAR chr;
    ULONG value;
  };

  const ULONG HexMapL = 16;
  CHexMap HexMap[HexMapL] =
  {
    {'0', 0}, {'1', 1},
    {'2', 2}, {'3', 3},
    {'4', 4}, {'5', 5},
    {'6', 6}, {'7', 7},
    {'8', 8}, {'9', 9},
    {'a', 10}, {'b', 11},
    {'c', 12}, {'d', 13},
    {'e', 14}, {'f', 15}
  };

  CHAR *s = value;
  *pulResultValue = 0;
  
  if (*s == '0'&&\
	  ( *(s + 1) == 'X')||\
	  ( *(s + 1) == 'x' ) )
  {	
	  s += 2;
  }

	if ( *s == '\0' )	
	{
		return FALSE;
	}
	
  bool firsttime = TRUE;
  while (*s )
  {
    bool found = FALSE;
    for (int i = 0; i < HexMapL; i++)
    {
      if (*s == HexMap[i].chr)
      {
        if (!firsttime) *pulResultValue <<= 4;
        *pulResultValue |= HexMap[i].value;
        found = TRUE;
        break;
      }
    }
    if (!found)
	{
		return FALSE;
	}
    s++;
    firsttime = FALSE;
  }
  return TRUE;
}

VOID SpaceSynchronization(	USHORT usStartingIndex, 
									USHORT usPreStrLen,
									UBYTE *paubSpaceStr )
{
	USHORT usSpaceLoopCnt;
	
	if ( NULL == paubSpaceStr )
	{
		return;	
	}

	if ( usPreStrLen > usStartingIndex )
	{
		usPreStrLen = 0;
		usStartingIndex = 3;
	}

	for ( usSpaceLoopCnt = usPreStrLen;
	      usSpaceLoopCnt < usStartingIndex;
		  ++usSpaceLoopCnt )
	{
		strcat((CHAR*)paubSpaceStr,
			   (CHAR*)" " );
		
		paubSpaceStr [usSpaceLoopCnt]=' ';
	}
	paubSpaceStr [usSpaceLoopCnt]='\0';
}

VOID TabSynchronizationInOutputFile( UBYTE ubTabCnt )
{
	FILE *fpOutputFile;

	fpOutputFile = NvramDumpConfigData.NVRAM_GetNvramOutputFileHandle();

	fprintf(fpOutputFile,"\n" );
	
	for ( UBYTE ubLoopCnt = 0; ubLoopCnt < ubTabCnt; ++ubLoopCnt )
	{
		fprintf(fpOutputFile,"\t" );
	}
}

int strn2ncpy( char*desc, char*src, int startIndex )
{
	int count = 0;
	if ( desc == NULL || src == NULL || !startIndex )
	{
		return 0;
	}

	if ( strlen(src)== 0||
		 strlen(src) < startIndex )
	{
		return 0;	
	}
	src += startIndex;
	while ( *desc++ = *src++ )
	{
		++count;	
	}
	return count;
}

