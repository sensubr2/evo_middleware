// EPG NVRAM Analyser.h : main header file for the EPG NVRAM ANALYSER application
//

#if !defined(AFX_EPGNVRAMANALYSER_H__46D5B06A_BCAB_4390_8317_8EE73D8DEFF8__INCLUDED_)
#define AFX_EPGNVRAMANALYSER_H__46D5B06A_BCAB_4390_8317_8EE73D8DEFF8__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols

typedef unsigned char UBYTE;
typedef unsigned short USHORT;
typedef signed short int   SHORT;     /* Signed   16 bit quantity  */
typedef unsigned long  int  ULONG;      /* Unsigned 32 bit quantity  */
typedef long  int  LONG;      /* Unsigned 32 bit quantity  */
typedef unsigned char BOOLEAN;
typedef char	CHAR, NVRAM_BYTE;

typedef enum
{
		/* 0x00 */ TEXT_FILE
	,	/* 0x01 */ BINARY_FILE
}FILE_MODE;

typedef enum
{
		/* 0x00 */	STRUCTURE_DATA_TYEP
	,	/* 0x01 */	PRIMITIVE_DATA_TYPE
	,	/* 0x02 */	UNION_STRUCT_DATA_TYPE
	,	/* 0x03 */	UN_KNOWN_DATA_TYPE
}DATA_TYPE_CLASS;

typedef enum
{
		/* 0x00 */	DISPLAY_AS_STRING
	,	/* 0x01 */	DISPLAY_AS_HEX
	,	/* 0x02 */	DISPLAY_AS_DECIMAL

}DATA_DISPLAY_FORMAT;

typedef enum
{
		/* 0x00 */	TEMPLATE_WITH_DATA
	,	/* 0x01 */	TEMPLATE_ONLY	
}DUMP_PARSING_MODE;

#define MAX_DIGIT_SUPPORT_FOR_EPG_OFFSET 5
#define MAX_LENGTH_OF_FILE_PATH_STR		 260
#define MAX_LENGTH_OF_FILE_NAME			 50	
#define NVRAM_VERSION_SZ                 4
#define NVRAM_FORMAT_VERSION_OFFSET		 1	
#define NVRAM_UPDATE_VERSION_OFFSET		 2 	
#define	STRUCTURE_TAG_START_INDEX		 10	

typedef struct
_NVRAM_BASE
{
    UBYTE   _inuse_and_checksum;
} NVRAM_BASE;

typedef struct
_NVRAM_VERSION
{
    UBYTE   _inuse_and_checksum ;
    /* Used to reset to defaults on format version change */
    UBYTE   format_version      ;
    /* Used to reset required paramters to defaults on update version change */
    UBYTE   update_version      ;
    /* To store the setup status done or not */
    UBYTE   setup_done          ;
} NVRAM_VERSION;

#define GET_CHECKSUM(data)	(((NVRAM_BASE *)data)->_inuse_and_checksum & 0x7f)
#define FIND_CHECKSUM(data,checksum) ( *checksum += (UBYTE)(data) )
#define	CSTR_TO_STR(CstringHandle) (PSTR)(LPCSTR)CstringHandle 

#define GET_FILE_NAME(X)	{\
								CString FileName;\
								FileName.Format(_T("%s"),\
								__FILE__ );\
								strn2ncpy(X,CSTR_TO_STR(FileName),FileName.ReverseFind('\\')+1);\
							}

#define	THROW_EPG_NVRAM_ERROR_MESSAGE(X)	{\
												CString ErrorMsg;\
												CHAR acFileName[MAX_LENGTH_OF_FILE_NAME];\
												GET_FILE_NAME(acFileName);\
												ErrorMsg.Format(_T("File:%s\nLine:%d\nError:%s"),\
													acFileName,\
													__LINE__,\
													X);\
												throw ErrorMsg;	\
											}
												

BOOLEAN ConvertHexStringToInteger( CHAR *value,
										ULONG *pulResultValue );

VOID SpaceSynchronization(USHORT ,USHORT ,UBYTE *);
VOID TabSynchronizationInOutputFile( UBYTE );
int strn2ncpy( char*desc, char*src, int startIndex );


/////////////////////////////////////////////////////////////////////////////
// CEPGNVRAMAnalyserApp:
// See EPG NVRAM Analyser.cpp for the implementation of this class
//

class CEPGNVRAMAnalyserApp : public CWinApp
{

private:
	PSTR			pacConfigProjectName;
	USHORT			EpgNvramDateoffset;
	FILE_MODE		NvramDumpFileFormat;
	FILE			*fpDumpFileHandle;
	FILE			*fpNvramOutputFileHandling;
	
public:
	UBYTE			ubEPGFormatVersion,
					ubEPGUpdateVersion;
	
	CEPGNVRAMAnalyserApp();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CEPGNVRAMAnalyserApp)
	public:
	virtual BOOL InitInstance();
	//}}AFX_VIRTUAL

// Implementation

	PSTR NVRAM_GetSelectProjectName(void);
	void NVRAM_SetSelectProjectName(PSTR );

	void NVRAM_SetEPGNvramDataOffset(USHORT);
	USHORT NVRAM_GetEPGNvramDataOffset (void);

	void NVRAM_SetNvramFileFormat( FILE_MODE );
	FILE_MODE NVRAM_GetNvramFileFormat (void);
	
	void NVRAM_SetNvramDumpFileHandle( FILE* );
	FILE* NVRAM_GetNvramDumpFileHandle (void);

	void NVRAM_SetNvramOutputFileHandle( FILE* );
	FILE* NVRAM_GetNvramOutputFileHandle (void);

	void NVRAM_SetNvramErrorMessage( CHAR* );
	CHAR* NVRAM_GetNvramErrorMessage ( );
	
	
	//{{AFX_MSG(CEPGNVRAMAnalyserApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////


//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_EPGNVRAMANALYSER_H__46D5B06A_BCAB_4390_8317_8EE73D8DEFF8__INCLUDED_)
