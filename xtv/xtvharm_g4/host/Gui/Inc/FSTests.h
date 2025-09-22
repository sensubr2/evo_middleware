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
*  File Name           : FSTests.h
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : Building blocks for file system testing purposes.
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 10:32p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/Gui/Inc/FSTests.h $Author: SWaksman
*$Date: 7/20/05 10:32p $Modtime:
*$Revision: 1 $Workfile:
*$History: FSTests.h $ 	File history, VSS format
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 10:32p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/Gui/Inc
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 6  *****************
 * User: Swaksman     Date: 10/16/02   Time: 11:57a
 * Updated in $/XTV/XTVHarmonizer/Modules/include
 * Add file divide api support.
 * 
 * *****************  Version 5  *****************
 * User: Swaksman     Date: 8/16/02    Time: 8:15a
 * Updated in $/XTV/XTVHarmonizer/Modules/include
 * Add GetLastError api.
 * 
 * *****************  Version 4  *****************
 * User: Swaksman     Date: 6/12/02    Time: 9:49a
 * Updated in $/XTV/XTVHarmonizer/Modules/include
 * Add PrintVer
 * 
 * *****************  Version 3  *****************
 * User: Swaksman     Date: 12/20/01   Time: 12:25p
 * Updated in $/XTV/XTVHarmonizer/Modules/include
 * Send invalid Handle a handle from the GUI.
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 12/06/01   Time: 7:53p
 * Created in $/XTV/XTVHarmonizer/Modules/FS/Common/INC
 * With streams read/write support.
 * 
 * *****************  Version 2  *****************
 * User: Swaksman     Date: 11/27/01   Time: 9:52a
 * Updated in $/XTV/XTVHarmonizer/Modules/include
 * MPEG stream read&write implementation.
 * 
 * *****************  Version  *****************
 * User: SWaksman       Date: 30/07/01    Time: 2:16p
 * Updated in $/XTV
 * Added new file header style

*******************************************************************************/
#include "XTVFSAPI.h"
/*#include "xtvfs.h"*/


/******************** TYPE DEFINITIONS ****************************************/

typedef short            fileType;

#define DATA			0x0001
#define MPEG			0x0002
#define LOOPING			0x0004

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

/******************** MODULE-LEVEL DATA ***************************************/

/******************** GLOBAL FUNCTIONS ****************************************/


/*Section A - Function For Testing Procedures :*/

/* 1 . Clean disk before creating new pattern*/
XTVFSSTATUS FSTests_CleanDisk(void);

/* 2 . Styling the disk as one of the disk styles.*/
XTVFSSTATUS FSTests_Style(int diskstyle);

/* 3 . Creating directory*/
XTVFSSTATUS FSTests_Mkdir(char *path);

/* 4 . Creating file*/
XTVFSSTATUS FSTests_CreateFile(char *filename,fileType type);

/* 5 . Seeking in a file*/
/*long FSTests_OpenAndSeek(char *filename,long offset,int origin);*/
XTVFSSTATUS FSTests_OpenAndSeek(char *filename,XI64* offset,int origin,XI64* result);

/* 6 . Writing to a file*/
long FSTests_OpenAndWrite(char *filename,long unitsize,long unitsnumber,char *whichBuffer);

/* 7 . Reading from a file*/
unsigned long FSTests_OpenAndRead(char *filename,int numbytes,int numofreads,int compare,char *whichBuffer);
/*int FSTests_OpenAndRead(char *filename,long numbytes,int compare,char *whichBuffer);*/

/* 8 . Closing opened file*/
XTVFSSTATUS FSTests_CloseFile(char *filename,xtvfsFile *handle);

/* 9 . Remove directory.*/
XTVFSSTATUS FSTests_Rmdir(char *path);

/*10 . Delete file.*/
XTVFSSTATUS FSTests_DelFile(char *filename);

/*11 . Rename file.*/
XTVFSSTATUS FSTests_Rename(char *oldfilename,char *newfilename);

/*12 . Set the current working directory.*/
XTVFSSTATUS FSTests_SetDirectory(char *path);

/*13 . Handle multiple file creation, renaming and removing.
	 data file or mpeg file, step 1-4*/
XTVFSSTATUS FSTests_MulCreRenaRem(fileType type, int step);

/*14 . Get directory structure as tree*/
XTVFSSTATUS FSTests_GetDirStruct(char *path,int withdots,char sub);
/*XTVFSSTATUS FSTests_GetDirStruct(char *path);*/

/*15 . Rewriting disk many times*/
XTVFSSTATUS FSTests_FillDisk(long howmanytimes);

/*16 . Read mpeg file through DMA*/
XTVFSSTATUS FSTests_Flush(char *filename , long user_handle);

/*17 . Open file already exist*/
XTVFSSTATUS FSTests_OpenFile(char *filename,xtvfsFile *handle,xtvfsMode mode);

/*18 . Create overloaded amount of files, for error respond checking*/
XTVFSSTATUS FSTests_CreateFiles(long numberoffiles,fileType type,int close);

/*19 . Invalid handle treating*/
XTVFSSTATUS FSTests_InvalidHandle(char actiontype,int invalid_handle);

/*20 . Get first entry in directory*/
XTVFSSTATUS FSTests_GFirst(xtvfsStatusObject *statobj , char *pattern);

/*21 . Get next entry in directory*/
XTVFSSTATUS FSTests_GNext(xtvfsStatusObject *statobj);

/*22 . Free resources of directory status object*/
XTVFSSTATUS FSTests_GDone(xtvfsStatusObject *statobj);

/*23 . Multiple file managing*/
XTVFSSTATUS FSTests_MultipleThreads(int step);

/*24 . Check if the file is a directory.*/
XTVFSSTATUS FSTests_IsDir(char *path,Nboolean *b_dir);

/*25 . Get status of the file attribute*/
XTVFSSTATUS FSTests_Stat(char *filename,XTVFSFileStatus *info);

/*26 . Get LBA of free contiguous blocks for DMA write operation.*/
/*XTVFSSTATUS FSTests_GetFreeBlocks(char *filename,long numblocks,LBA *lba);*/
XTVFSSTATUS FSTests_GetFreeBlocks(char *filename,XI64* numblocks,LBA *lba);

/*27 . Get LBA of allocated blocks for DMA read operation.*/
/*XTVFSSTATUS FSTests_GetAllocatedBlocks(char *filename,long offset,long *numblocks,LBA *lba);*/
XTVFSSTATUS FSTests_GetAllocatedBlocks(char *filename,XI64* offset,XI64 *numblocks,LBA *lba);

/*28 . Allocate space for mpeg recording and check the allocation by comparing.*/
/*XTVFSSTATUS FSTests_AllocationTest(char *filename,int numofallocations,long sizeofblock,long *allocated);*/
XTVFSSTATUS FSTests_AllocationTest(char *filename,int numofallocations,XI64* sizeofblock,long *allocated);

/*29 . Record MPEG stream.
XTVFSSTATUS FSTests_RecordMPEG(char *filename,unsigned long blocksize);*/
/*29 . Simulate MPEG stream writing.*/
XTVFSSTATUS FSTests_MPEGStreamWrite(char *filename,unsigned long user_blocksize,int sleeptime,int numofwritings,char *whichBuffer);
/*XTVFSSTATUS FSTests_MPEGStreamWrite(char *filename,unsigned long blocksize,int sleeptime,int numofwritings);*/

/*30 . Check the recording MPEG stream by playing it.
XTVFSSTATUS FSTests_PlayMPEG(char *filename,long offset,unsigned long blocksize);*/
/*30 . Check the simulating of the MPEG stream recording by simulating of playing it.*/
/*XTVFSSTATUS FSTests_MPEGStreamRead(char *filename,long offset,unsigned long blocksize);*/
XTVFSSTATUS FSTests_MPEGStreamRead(char *filename,XI64* offset,unsigned long user_blocksize,char *whichBuffer);
/*XTVFSSTATUS FSTests_MPEGStreamRead(char *filename,XI64* offset,unsigned long blocksize);*/

/*32 . Returns disk information.*/
XTVFSSTATUS FSTests_DiskInfo(char* drive , XTVFSSpaceInfo *diskInfo );

/*35 . Returns last error.*/
XTVFSSTATUS FSTests_GetLastError(void);

/*36 . Chop head of file into a new file (for RB usage).*/
XTVFSSTATUS FSTests_FileDivide(char *filename, XULONG size, char *newFileName);

/*50 . Prints FSTests.c version */
/*SWaksman 6/11/02*/
#define XHARMDBG(X)    printf##X
void PrintFSTestsVer(void);

/*Section B - Functions For Analyzing The Tests Results :

// 1 . Checks sector 0 structure.
// 2 . Checks the FAT content.
// 3 . Checks directory structure.
// 4 . Checks directory format.
// 5 . Checks that there are not invalid files.
// 6 . Checks that the directory/file last FAT allocation sign as EOF. 
// test2
// 7 . Checks the subdirectory cluster number.
// test5(compare tool)
// 8 . Checks that the content of file is as expected.
// test101
// 9 . Checks the file that has been read.
// test102
//10 . Checks if the size of file is as expected.
//11 . Checks the last change date.
// test104
//12 . Checks the chaining of a file in the fat.
// test200
//13 . Checks a file definition.*/
