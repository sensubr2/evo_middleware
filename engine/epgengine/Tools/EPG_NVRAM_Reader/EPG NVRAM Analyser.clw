; CLW file contains information for the MFC ClassWizard

[General Info]
Version=1
LastClass=CColumnTree
LastTemplate=CDialog
NewFileInclude1=#include "stdafx.h"
NewFileInclude2=#include "EPG NVRAM Analyser.h"

ClassCount=6
Class1=CEPGNVRAMAnalyserApp
Class2=ProjectConfigDlg
Class3=CAboutDlg

ResourceCount=6
Resource1=IDD_ABOUTBOX
Resource2=IDR_MAINFRAME
Resource3=IDD_CAUTION_DIALOG
Class4=ErrorDig
Class5=CEPGDataTree
Resource4=IDR_ACCELERATOR1
Class6=CColumnTree
Resource5=IDD_EPGNVRAMANALYSER_DIALOG
Resource6=COLUMN_TREE

[CLS:CEPGNVRAMAnalyserApp]
Type=0
HeaderFile=EPG NVRAM Analyser.h
ImplementationFile=EPG NVRAM Analyser.cpp
Filter=N

[CLS:ProjectConfigDlg]
Type=0
HeaderFile=ProjectConfigDlg.h
ImplementationFile=ProjectConfigDlg.cpp
Filter=D
BaseClass=CDialog
VirtualFilter=dWC
LastObject=IDOK

[CLS:CAboutDlg]
Type=0
HeaderFile=ProjectConfigDlg.h
ImplementationFile=ProjectConfigDlg.cpp
Filter=D
LastObject=CAboutDlg

[DLG:IDD_ABOUTBOX]
Type=1
Class=CAboutDlg
ControlCount=4
Control1=IDC_STATIC,static,1342177283
Control2=IDC_STATIC,static,1342308480
Control3=IDC_STATIC,static,1342308352
Control4=IDOK,button,1342373889

[DLG:IDD_EPGNVRAMANALYSER_DIALOG]
Type=1
Class=ProjectConfigDlg
ControlCount=12
Control1=IDOK,button,1342242817
Control2=IDCANCEL,button,1342242816
Control3=IDC_PROJECT_LIST_COMBO,combobox,1344340227
Control4=IDC_STATIC,static,1342308353
Control5=IDC_FILE_BROWSE_BUTTON,button,1342242816
Control6=IDC_TEXT_FILE_RADIO,button,1342177289
Control7=IDC_BINARY_FILE_RADIO,button,1342177289
Control8=IDC_EPG_STARTING_OFFSET,edit,1350631552
Control9=IDC_STATIC,static,1342308353
Control10=IDC_STATIC,static,1342308353
Control11=IDC_FILE_PATH_EDIT,edit,1350633600
Control12=IDC_STATIC,static,1342308352

[CLS:ErrorDig]
Type=0
HeaderFile=ErrorDig.h
ImplementationFile=ErrorDig.cpp
BaseClass=CDialog
Filter=D
LastObject=IDOK
VirtualFilter=dWC

[DLG:IDD_CAUTION_DIALOG]
Type=1
Class=ErrorDig
ControlCount=2
Control1=IDOK,button,1342242817
Control2=IDC_STATIC,static,1342308353

[CLS:CEPGDataTree]
Type=0
HeaderFile=EPGDataTree.h
ImplementationFile=EPGDataTree.cpp
BaseClass=CDialog
Filter=D
LastObject=CEPGDataTree
VirtualFilter=dWC

[CLS:CColumnTree]
Type=0
HeaderFile=ColumnTree.h
ImplementationFile=ColumnTree.cpp
BaseClass=CDialog
Filter=D
LastObject=IDC_BUTTON1
VirtualFilter=dWC

[DLG:COLUMN_TREE]
Type=1
Class=CColumnTree
ControlCount=4
Control1=IDC_STATIC_COLUMN_TREE,static,1342308864
Control2=IDC_EXPAND_BUTTON,button,1342242816
Control3=IDC_BUTTON1,button,1342242816
Control4=IDOK,button,1073807360

[ACL:IDR_ACCELERATOR1]
Type=1
Class=?
Command1=IDC_FILE_BROWSE_BUTTON
Command2=IDCANCEL
Command3=IDC_EXPAND_BUTTON
Command4=IDOK
Command5=IDC_STATIC_COLUMN_TREE
Command6=IDC_BUTTON1
CommandCount=6

