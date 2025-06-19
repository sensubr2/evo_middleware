// EPGDataTree.cpp : implementation file
//

#import <msxml3.dll> 
using namespace MSXML2;

#include "stdafx.h"
#include "EPG NVRAM Analyser.h"
#include "EPGDataTree.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern CEPGNVRAMAnalyserApp NvramDumpConfigData;

/////////////////////////////////////////////////////////////////////////////
// CEPGDataTree dialog


CEPGDataTree::CEPGDataTree(CWnd* pParent /*=NULL*/)
	: CDialog(CEPGDataTree::IDD, pParent)
{
	//{{AFX_DATA_INIT(CEPGDataTree)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}



void CEPGDataTree::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CEPGDataTree)
	DDX_Control(pDX, IDC_DATA_TREE, m_EPGDataTree);
	DDX_Control(pDX, IDC_TEMPLATE_TREE, m_EPGTemplateTree);
	//}}AFX_DATA_MAP
 }




BEGIN_MESSAGE_MAP(CEPGDataTree, CDialog)
	//{{AFX_MSG_MAP(CEPGDataTree)
		// NOTE: the ClassWizard will add message map macros here
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CEPGDataTree message handlers
