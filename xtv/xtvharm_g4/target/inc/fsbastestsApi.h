/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : fsbastestsApi.h
*  Author              : Tomer Ben Simon
*  Originated          : 30/07/01 
*
*  Description         : This file have functions that check the XTVFS API xtt-42 file 
*                      
*
******************************************************************************/

/********************************************************************\
\ INCLUDE FILES
\********************************************************************/
/* Project include files */
#include "xtvfsapi.h"

#ifdef HARM_HDD_HEALTH_SUPPORT
#include "xtvhd.h"        /*  Itzik: this this should be delete after you insert the new FS */
#include "xtvhdtests.h"
#endif


/********************************************************************\
\ DEFINITIONS
\********************************************************************/


/********************************************************************\
\ FUNCTION PROTOTYPES
\********************************************************************/
/*============================================================================*\
  \Function API42_OpenWriteRenameCloseDel
  \Description: #1. Run Basic xtvfs API tests open write rename close delete
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_OpenWriteRenameCloseDel(char *filename,xtvfsMode mode);

/*============================================================================*\
  \Function API42_OpenWriteSeekReadRenameCloseDel
  \Description: #2. Run Basic xtvfs API tests open write seek read rename close delete
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_OpenWriteSeekReadRenameCloseDel(char *filename,xtvfsMode mode);

/*============================================================================*\
   \Function API42_GetMaxOffset
  \Description: #3. Run basic XTVFS api with GetMaxOffset functio
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_GetMaxOffset(char *filename,xtvfsMode mode);

/*============================================================================*\
   \Function API42_SetSize
  \Description: #3. Run basic XTVFS api with SetSize function
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_SetSize(char *filename,xtvfsMode mode);

/*============================================================================*\
 \Function API42_GetSize
  \Description: #3. Run basic XTVFS api with API42 GetSize function
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_GetSize(char *filename,xtvfsMode mode);

/*============================================================================*\
   \Function API42_Truncate
  \Description: #3. Run basic XTVFS api with API42 Truncate function
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_Truncate(char *filename,xtvfsMode mode);

/*============================================================================*\
  \Function API42_stat
  \Description: #3. Run basic XTVFS api with API42 stat function
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_stat(char *filename,xtvfsMode mode);

/*============================================================================*\
  \Function API42_MkDirRmDir
  \Description: #1. Run Basic xtvfs API tests Make Dir Remove Dir and sub dir
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_MkDirRmDir(char *filename);

/*============================================================================*\
 \Function API42_GFirstGDone
  \Description: #3. Run basic XTVFS api with API42 GFirst GDone
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_GFirstGDone(xtvfsMode mode,char *filename);

/*============================================================================*\
  \Function API42_GFirstGDone
  \Description: #1. Run Basic xtvfs API tests open write seek read rename close delete
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS API42_Enumerate(xtvfsMode mode,char *filename);

/*============================================================================*\
  \Function API42_Enumerate
  \Description: #1. Run Basic xtvfs API tests open write seek read rename close delete
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_FLASH_Sanity21(XFS_CHECK_MODE mode);
/*============================================================================*\
  \Function Save_ROOT_DIR_CP0_Size 
  \Description: Write to file the ROOT_DIR_CP0 size
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The test that should run. 		
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS Save_ROOT_DIR_CP0_Size(char *filename,xtvfsMode mode);

XTVFSSTATUS Read_ROOT_DIR_CP0_Size(char *filename,xtvfsMode mode);

XTVFSSTATUS GetRealSize(char *filename,xtvfsMode mode);

XTVFSSTATUS LoadScript0();

XTVFSSTATUS runScript0();

XSTATUS wait_till_finished(void);
void wait_till_eof(void);
void wait_till_running(int timeToWaitAfterRunning);
XSTATUS PDL_OF_str_Test(int sec2Wait,XBOOL eof);
XSTATUS PDL_OF_TOC_Test_Tailor_str_With_Stop_DL(int sec2Wait,XBOOL eof); 
XSTATUS PDL_OF_TOC_Test_Asset4(void);
XSTATUS PDL_OF_TOC_Test_Asset4_index(void);
XSTATUS ImportNffFile2MDI(void);
XSTATUS PDL_OF_TOC_Test_Asset4_str(int sec2Wait,XBOOL eof);
XSTATUS PDL_OF_TOC_Test_Asset4_str_With_Stop_DL(int sec2Wait,XBOOL eof);
XSTATUS PDL_OF_TOC_Test_Asset4_Part_Str(int sec2Wait,XBOOL eof);
XSTATUS PDL_OF_TOC_Test_Trailor_Part_Str(int sec2Wait,XBOOL eof);
