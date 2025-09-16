/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Extent subsystem implementation.
   The file is actually divided into several parts, as follows :

  1. Extent Manager API functions (Prototypes are in extent.h header file).
  2. Extent Manager Utilities (shared to extent components) (Prototypes are in 
      ExtManager.h header file)
  3. Extent Manager Internal Utilities (Prototypes defined in this file).
  4. Extent Manager Internal functions (Prototypes defined in this file).


   Project:		XTV
   Module:		XTVFS
   File:		extentw.c

  ===========================================================================
  VSS file:    $Workfile: extentw.c $    $Revision: 131 $
  VSS last change:    $Author: Obeneliy $    $Date: 29/08/04 1:49p $    $Modtime: 29/08/04 12:42p $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <assert.h>
#include <string.h>
#include <stdio.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvfs.h"
#include "xtvdisk.h"
#include "extent.h"
#include "xtvporting.h"
#include "xtvfsutil.h"
#include "freespace.h"
#include "extmanager.h"
#include "exttab_io.h"
#include "xtvfstest.h"
#include "xtvfs_xdebug.h"
#include "ExtentClusterApi.h"
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("extentw.c",XFS)  
/* ExtentGetTable definitions */
#define EXTENT_ANY_TABLE    (-1)            /* Get any table */
#define EXTENT_LAST_TABLE   (-99)           /* Get the last table */

#define BLADE_FREE          -1

#define EXTENT_XERR_GO(exp)  if ( !(exp) ) { XDEBUG_ERROR_2(0u,"Error in file=%s, line=%d !!!!!",__FILE__,__LINE__); goto EXTENT_EXIT_POINT; }
#define EXTENT_XERR_RAISE(stat_exp,err)  { stat_exp = (err); XDEBUG_ERROR_2(0u,"Error in file=%s, line=%d !!!!!",__FILE__,__LINE__); goto EXTENT_EXIT_POINT; }

typedef enum _EXTENT_POOL_MEM_STATE {
	EXTENT_POOL_MEM_STATE_UNDEF = 0, 
	EXTENT_POOL_MEM_STATE_UNUSED,
	EXTENT_POOL_MEM_STATE_HIJACKED,	/* extent buffer is used by other clients */
	EXTENT_POOL_MEM_STATE_USED,		/* extent buffer is used by extent manager */
	EXTENT_POOL_MEM_STATE_LAST
} EXTENT_POOL_MEM_STATE; 

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/
extern const int g_StreamAllocationUnit;    /* Stream cluster size (in sectors) */
extern const char *extmngr_ver_version_str; /* Extent subsystem version number */

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static BLADE blade[MAX_BLADES_COUNT];

/* should not be directly used in the program */
static EXTENT_FILE		s_ExtentFilePoolMem[MAX_OPENED];   /* Memory pool of EXTENT_FILE structures */
                                                           /* Up to MAX_OPENED Extent files can be opened simultaneously */
static EXTENT_WINDOW	s_ExtentWindowPoolMem[MAX_OPENED]; /* Memory pool of EXTENT_WINDOW structures */
static char    			s_ExtentPoolMem[(MAX_OPENED * EXTENT_TABLE_SIZE) + BUFFER_ALIGNMENT ]; /* Memory pool of EXTENT structures for extent tables */

static EXTENT_POOL_MEM_STATE	s_ExtentPoolMemState = EXTENT_POOL_MEM_STATE_UNUSED ; /* State of allocation of extent pool */
static int				sbInitialized = 0;                 /* Extent subsystem initialization indication */

static char tmpName[MAX_NUM_PHYS_PARTS][FILE_NAME_SIZE];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*----------------------------------------------*/
/* Extent Manager Internal Utilities Prototypes */
/*----------------------------------------------*/
static int            GetFreeFile(void);
static void           FreeExtentFile(EXTENT_FILE* pextent_file);
static int            GetFreeWindow(void);
static BLADE*         AllocateBlade(void);
static void           FreeBlade(BLADE* pblade);
static XTVFSSTATUS    GetExtentWindowFromDisk (int ExtFileMemHanlde, unsigned long table_number);
#ifdef OWN_CLUSTER_BUFFER
static 
#endif
EXTENT_WINDOW* GetExtentWindowFromPool(int ExtWinMemHandle);
static void           ExtentWindowSetLooping(EXTENT_WINDOW* pwindow);
static void           ExtentWindowSetNotInitialised(EXTENT_WINDOW* pwindow);
static XTVFSSTATUS    SetBladeFromTable(int ExtFileMemHandle);
static int            ExtentWindowIsInitialised(EXTENT_WINDOW* pwindow);
static int            ExtentWindowIsLooping(EXTENT_WINDOW* pwindow);
static XTVFSSTATUS    SearchLinkedFiles4Window (int ExtFileMemHanlde, unsigned long table_number, 
												EXTENT_WINDOW **pwindow, EXTENT_FILE **plinkedFile);

/*----------------------------------------------*/
/* Extent Manager Internal functions Prototypes */
/*----------------------------------------------*/
/* Internal functions used by Extent File Open */
static XTVFSSTATUS    SetExtentForTruncate (int ExtFileMemHandle);
static XTVFSSTATUS    ExtOpenMode(int extFileMemHandle, enum FileOpenFlag openFlag, int context);								
static XTVFSSTATUS    SetExtentForLooping (int ExtFileMemHandle, int context);
static XTVFSSTATUS    ExtentReadFileInit(int table_number);
static XTVFSSTATUS    ExtentBreakLinksTo (int ExtFileMemHandle);

/* Internal functions used by Extent Cut or Divide  */
static XTVFSSTATUS    IsOnSamePpartByName(int ppartno,int ext_mem_handle, char *file_name,int *is_same);
static XTVFSSTATUS    FindMaxAlreadyOpenedFile(int ext_handle, int *max_opened_extent_handle);
#if defined(FREE_SPACE) && !defined(LOW_FREE_SPACE)
static XTVFSSTATUS    GetPpartNumberFromExtMemHandle(int ExtFileMemHandle,int *ppartno);
#endif
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-\
    /1. Extent Manager API functions (Prototypes are in extent.h header file)
\-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*===========================================================================*/
static void InitExtentData(int ppartno)
/*!<
  \-Description : 
      Init the arrays of extent data
      On XTVFS initilaization, reset all data variables and array.
	  On physical partition initilaization, check endiann status.
  \-Parameters
      \- ppartno  in : physical partition number
\*===========================================================================*/
{
	int  i;
	EXTENT* extent_table_start = 0;
#ifdef DISK_DIFFERENT_END
	int  is_determined_end;
#endif

   /* if (MAX_NUM_PHYS_PARTS == ppartno) init all physical partitions' data because it's XTVFS initialization */
	if(MAX_NUM_PHYS_PARTS == ppartno){
		memset(s_ExtentFilePoolMem,0,sizeof(s_ExtentFilePoolMem));
		memset(s_ExtentWindowPoolMem,0,sizeof(s_ExtentWindowPoolMem));
		memset(s_ExtentPoolMem,0,sizeof(s_ExtentPoolMem));
		/* Mark all blades are free */
		for(i = 0; i < MAX_BLADES_COUNT; i++){
			blade[i].ExtentNumber = BLADE_FREE;
		}
		/* initialize ExtentTable member of the EXTENT_WINDOW */
		extent_table_start = (EXTENT*)((((XULONG)s_ExtentPoolMem + BUFFER_ALIGNMENT - 1)/ BUFFER_ALIGNMENT) * BUFFER_ALIGNMENT); 
		assert((EXTENT_TABLE_SIZE % BUFFER_ALIGNMENT) == 0);
		for(i = 0; i < MAX_OPENED; i++){
			s_ExtentWindowPoolMem[i].ExtentTable = extent_table_start;
			extent_table_start += MAX_EXTENTS_COUNT;
		}
		
		sbInitialized = 0; 
	}
	
#ifdef DISK_DIFFERENT_END
	else if(IS_VALID_PPART_NUMBER(ppartno)){
		is_determined_end = CheckDiskDifferentEnd(ppartno);
		if(is_determined_end){
			XDBG_Printf("\nXTVFS::InitExtentData physical partition(= %d) XTVFS succeeded in determining the endiannes type. It is",ppartno);
			if(IsDiskDifferentEnd(ppartno))
				XDBG_Printf(" different from STB. \n");
			else
				XDBG_Printf(" the same as STB \n");
		} else 
			XDBG_Printf("\nXTVFS::InitExtentData physical partition(= %d), XTVFS succeeded in determining the endiannes type: use STB's one \n",ppartno);
	}
#endif /*DISK_DIFFERENT_END*/
	
}

/*===========================================================================*/
void ExtentInit(void)
{

	XDBG_Printf("SZ@NDS XTVFS: ExtentInit :  %s, MAX_OPENED = %d \n", 
		extmngr_ver_version_str, MAX_OPENED);
	/* If Extent subsystem is already initialized, exit */
	if(sbInitialized) {
		return;
	}
    /* Reset extent memory pools */
    InitExtentData(MAX_NUM_PHYS_PARTS);
	/* Extent subsystem is initialized */
	sbInitialized = 1;
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: ExtentInit finished\n");
#endif
}
/*===========================================================================*/
XTVFSSTATUS ExtSemInit(void)
{
	/* This function needed only for backward compatability to old version of extent manager */
	return XTVFS_SUCCEED;
}
/*===========================================================================*/
int IsExtInitialized(void)
{
	return sbInitialized;
}
/*===========================================================================*/
void ExtentFinish(void)                
{
	sbInitialized = 0;
}
/*===========================================================================*/
XTVFSSTATUS ExtentFileOpen(char* StrFileName, FILE_OPEN_FLAG openFlag, 
								int *phandle, int context)
/*!<
  \ Detailed Description : 
     1. If Extent subsystem is not initialized, exit with error.
	 2. Validate function arguments.
	 3. Build the Extent file mode & flag from the Stream file mode.
	 4. Build the Extent file name from the Stream file name. The physical partition's letter is parsed
	     out, because the name is used later to identify linked files, and we want to avoid
		 missed identification because one name is with physical partition letter and one without.
     5. If the mode is truncate, the extent file is deleted. Note that there is a possibility 
	     that the extent file is not exist. In this case, this is not an error !!.
	 6. Request Extent Semaphore.
	 7. Allocate an Extent file entry from the Extent files pool.
	 8. Open the Extent file on disk.
	 9. Setting parameters in the Extent file entry (file handle, Stream file name).
	10. Find linked files. Linked files are opened instances of the same file. This is essential
	     in order that all the instances will use the most updated extent data.
		If we find linked data, we linked the files, and linked the new file extent window
		to the same window of the first linked file (just for now). 
		We also check the Looping indication, and if needed, set the flag in all the windows,
		and link (and if needed allocate) the Blade to all the linked files and the new file.
	11. Deal with all the open modes possibilities : 
	        a. Append    : Needs the last extent window.
			b. Looping   : Needs the first extent window (apparently), and in any case - allocate Blade.
			c. Read-Only and Regular-Write : For now can use any window.
			d. Truncate  : The file has just been deleted (no linked files), and no tables. Just 
			                need to init the extent management parameters. 
		When trying to get the requested window, we first try to search it whithin the linked
		 files, and if not found read it from the disk.
	12. For files mode Regular Write, Append, Looping, Truncate - the extent file entry write file indication 
	     is set to TRUE.
	13. Validate that before exit the extent window is fully initialized.
	14. Release the Extent semaphore.
	15. Return extent file handle, which is index to theentry in the extent files pool
	     (called here ExtentFileMemoryHandle).
    openFlag can be 0 (which is WFOF_RegularWrite mode).
\*===========================================================================*/
{
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window;
	XTVFSSTATUS		ret = XTVFS_SUCCEED;
	int             ExtFileMemHandle = -1;
    int             ppartno;
	unsigned long 	start_time, open_time;
	int				is_ext_sem_taken = 0, is_ext_file_allocated = 0, is_file_opened = 0;
	XDEBUG_DEFINE_FUNC(ExtentFileOpen); 
	
	start_time = X_NDS_OS_Get_Time_In_Ticks();
	
	/* If Extent subsystem is not yet initialzied, exit with error */
	XERR_CHECK_RAISE(sbInitialized, ret, XTVFS_E_INIT);
	/* Check function arguments */
	/* 1. Error if phandle (which is pointer) = 0 */
	/* 2. Error if no file name */
	XERR_CHECK_RAISE(phandle && strlen(StrFileName), ret, XTVFS_ERROR);

    /* Initialize to error */
	*phandle = (xtvfsFile)WRONG_HANDLE;
	ExtIn();
	is_ext_sem_taken = 1;
	
	/* Allocate free extent file entry in the Extent files pool */
	ExtFileMemHandle = GetFreeFile();
	XERR_CHECK_RAISE(ExtFileMemHandle, ret, XTVFS_E_MFILE);
	is_ext_file_allocated = 1;
	/* Get pointer to the extent file entry in the pool */
	pextent_file = GetExtentFile(ExtFileMemHandle);
	/* Save the Stream file name in the extent file memory handle */ 
	pc_str2upper(pextent_file->StreamFileFullName , StrFileName);
	pextent_file->Name = pc_parseppart(&ppartno, pextent_file->StreamFileFullName , context);
	XERR_CHECK_RAISE(pextent_file->Name, ret, XTVFS_E_ARGUMENT);
	ret = ExtentFileOpenOnDisc(ppartno, ExtFileMemHandle, context, openFlag);
	XERR_CHECK_RAISE((XTVFS_SUCCEED == ret) && (pextent_file->Handle != -1), ret, 
						ret ? ret : XTVFS_ERROR);
	is_file_opened = 1;
	pextent_file->pStreamLogicalPart = pc_prtno2prt(ppartno, STREAM_PARTITION, 1);
	XERR_CHECK_RAISE(pextent_file->pStreamLogicalPart, ret, XTVFS_ERROR);
	ret = ExtOpenMode(ExtFileMemHandle, openFlag, context);
	XERR_GO(XTVFS_SUCCEED == ret);
	/* All stream files are Looping */
	ret = SetExtentForLooping (ExtFileMemHandle,context);
	XERR_GO(XTVFS_SUCCEED == ret);
    /* Validate that window is initialized */
	pextent_window = pextent_file->pExtentWindow ;
	
	XERR_CHECK_RAISE(ExtentWindowIsInitialised(pextent_window), ret, XTVFS_ERROR);
	ExtOut();
	is_ext_sem_taken = 0;
	*phandle = ExtFileMemHandle;
	XDEBUG_LOW_REPORT_4(0U," finished, ExtentFileName %s, Flag %d, ExtFileMemHandle = %d, context %d\n",
		pextent_file->ExtentFileFullName, openFlag, ExtFileMemHandle ,context);
	open_time = X_NDS_OS_Get_Time_In_Ticks();
	if((open_time - start_time) >= X_NDS_OS_Time_Tick_Per_Sec())
	{
		XDEBUG_ERROR_2(0U, "total time = %lu, Tick_Per_Sec = %lu",
			open_time - start_time, X_NDS_OS_Time_Tick_Per_Sec());
	}

XDEBUG_EXIT_POINT
	
	if (XTVFS_SUCCEED !=ret){
		if(is_ext_file_allocated){
			FreeExtentFileResources(ExtFileMemHandle);
		}
		if(is_ext_sem_taken){
			ExtOut();
		}
		if(is_file_opened){
			po_close (*phandle);
		}
		*phandle = (xtvfsFile)WRONG_HANDLE;
	}
	SetContextErr(context, ret);
	return ret;
}
/*===========================================================================*/
XTVFSSTATUS ExtClose (xtvfsFile fileHandle)
/*!<
  \ Detailed Description : 
	 1. Check that file descriptor specified is a Stream file :
	     a. Convert the Stream file descriptor to Stream file structure.
		 b. Get file's attribute.
		 c. Validate this is a Stream file.
	 3. Get the Extent file memory handle from the file structure.
	 4. Call ExtentFileClose to close the extent file.
	 5. Delete the Extent file handle from the Stream file structure.
\*===========================================================================*/
{
	PC_FILE *		pfile;
	int             ExtFileMemHandle;
	XTVFSSTATUS     status = XTVFS_ERROR;

	XDEBUG_DEFINE_FUNC(ExtClose); 

	XDEBUG_LOW_REPORT_1(0u, "OB@NDS: ExtClose started, StrFileHandle %d",fileHandle);

	/* Convert Stream file descriptor to file structure */
	pfile = pc_fd2file_ignore_zombie(fileHandle, 0);
	if(NULL == pfile) {
		XERR_RAISE(status, XTVFS_E_HANDLE) ; 
	}
	/* Get Extent file memory handle (index to extent files pool) */
	ExtFileMemHandle = pfile->ext_file_mem_handle;
    /* Is Stream file ? */
	if (!(ExtFileMemHandle)){
		/* No, not Stream file, so it doesn't have an Extent file */
		XDEBUG_LOW_REPORT_1(0u,"OB@NDS: ExtClose finished, No STREAM File, StrFileHandle %d",fileHandle);
	} else {
		/* Stream file */
		/* Set Extent handle to 0 in Stream file structure */
		pfile->ext_file_mem_handle = 0;
		/* Close the Extent file */
		status = ExtentFileClose (ExtFileMemHandle);
		XERR_GO(XTVFS_SUCCEED == status) ; 
	}
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT 
	XDEBUG_LOW_REPORT_1(0u,"OB@NDS: ExtClose finished, StrFileHandle %d",fileHandle);
	set_errno(status);
	return status;
}

/*===========================================================================*/
XTVFSSTATUS ExtentFileClose(int ExtFileMemHandle)
/*!<
  \ Detailed Description : 
     1. If Extent subsystem is not initialized, exit with error.
	 2. Validate the Extent file memory handle.
	 4. Request for Extent semaphore.
	 5. If the file was opened for writing, write the table from memory to the file on disk.
	 6. Close the extent file on disk.
	 7. Free the extent file resources (window, file, blade) from the pools.
	 8. Release the Extent semaphore.
\*===========================================================================*/
{
	EXTENT_FILE*	pextent_file = ((EXTENT_FILE *)WRONG_HANDLE);
	XTVFSSTATUS     status = XTVFS_ERROR;
    int             handle;
	int semTaken = FALSE ; 
		
	XDEBUG_DEFINE_FUNC(ExtentFileClose);

	XDEBUG_LOW_REPORT_1(0u,"ExtentFileClose started, ExtFileMemHandle %d",ExtFileMemHandle);

    /* If extent subsystem is not initialized yet, exit with error */
	if(!sbInitialized) {
		XERR_RAISE(status,XTVFS_E_INIT);
	}

    /* Check functions arguments */
	if (WrongExtFileMemHandle(ExtFileMemHandle)) {
		XERR_RAISE(status,XTVFS_E_HANDLE);
	}

	/* Request Extent semahpore */
	ExtIn();
	semTaken = TRUE ; 
	/* Get pointer to extent file entry in the extent files pool */
	pextent_file = GetExtentFile(ExtFileMemHandle);
	if ( ((EXTENT_FILE *)WRONG_HANDLE) == pextent_file) {
		XERR_RAISE(status,XTVFS_ERROR);
	}
	/* If the file was opened for writing, we need to write the extent table from the 
	   memory to the file on disk  */
	if( (FALSE == pc_fd_is_zombie(pextent_file->Handle)) && (pextent_file->bWrite)) {
		status = ExtentWriteTableToDisk(ExtFileMemHandle);
		XERR_GO(XTVFS_SUCCEED == status);
	}
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if (((EXTENT_FILE *)WRONG_HANDLE) != pextent_file) {
		/*Keep the handle of the extent in PC_FILE pool*/
		handle = pextent_file->Handle ;
		/* Free Extent Resources first for nat having situation of extent memory pointing to empty PC_FILE */
		FreeExtentFileResources(ExtFileMemHandle);
		/* Close the extent file on disk */
		status = po_close(handle);
		if (XTVFS_SUCCEED != status) {
			XDEBUG_ERROR_1(0u, "handle %d could not be closed",handle) ; 
		}
	}

	if (TRUE == semTaken) {
	   /* Release Extent semaphore */
		ExtOut();
	}
	XDEBUG_LOW_REPORT_2(0u, "ExtentFileClose finished, ExtFileMemHandle %d, status = 0x%x",ExtFileMemHandle,status);
	set_errno(status);
	return status;
}

#if defined(FREE_SPACE) && !defined(LOW_FREE_SPACE) // currently is not used and didn't check after refactoring
XTVFSSTATUS FreeSpace(int ppartno)
{
	XTVFSSTATUS ret;
	int ExtFileMemHandle, subtable_number;
	XI64* xsize, offset;
	long			high;
	XULONG			low ;
	CLUSTERTYPE begin;
	int readen, j;
	EXTENT_FILE* pfile;
	EXTENT_WINDOW* pextent_window;
	EXTENT* ptable;

    /* Open the Extent file for reading */
	ret = ExtentFileOpen(fileName,WFOF_ReadOnly,&ExtFileMemHandle,context);
	if(ret)
		return (XTVFS_ERROR);

	pfile = GetExtentFile(ExtFileMemHandle);
	/* Get Stream file size */
	XTVFS_GetSize(pfile->Handle, &*xsize);
	XI64GetLong(&*xsize, &high, &low);
	XDBG_Printf("SZ@NDS: ExtentFileDelete:ppartno = %d, ext filesize = %d\n",
			ppartno, low);
	/* Get pointer to Extent Table (the last extent table) */
	pextent_window = pfile->pExtentWindow;
	ptable = pextent_window->ExtentTable;
	/* If file was cut or divided, get its minimal offset */
	if (pfile->pCuttingEdge) {
		begin = FileOffsetGet(pfile);
	}
	/* Loop on all the extent tables, Begins with the last table to the first */
	for (subtable_number = pextent_window->TablesCount - 1;
			subtable_number >= 0; subtable_number--) {
		XI64SetLong(&offset, 0,EXTENT_TABLE_SIZE * subtable_number);
		ret = po_lseek(pfile->Handle, &offset, XFS_SEEK_MODE_SET, 0);
		ret = ExtentTableRead(pfile->Handle,  ptable, EXTENT_TABLE_SIZE, &read);
		read /= sizeof(EXTENT);
		if(ret || (read < 2))
			break;
		for(j = read - 2; j >= 0; j--) {
			long delta, base = (long) ptable[j].cl_offset;
			if(base < begin ) {
				if ((long) ptable[j + 1].cl_offset <= begin) {
					subtable_number = -1;			/* to leave outer loop */
					break;
				}
				base = begin;
			}
			delta = (long) ptable[j + 1].cl_offset - base;
			if(delta <= 0) {
				subtable_number = -1;			/* to leave outer loop */
				break;
			}
			FreeSpaceAdd(ppartno,
					ptable[j].cl_start + base - ptable[j].cl_offset, delta); /* Add contiguous block to  free space */
		}
		if ((long) ptable[0].cl_offset <= begin) {
			break;
		}
	}
#ifdef XTVFS_FSM_CONFIG_FREE_SPACE_CHECK
	FreeSpaceCheck(ppartno,1);
#endif
	ExtentFileClose(ExtFileMemHandle);
}
#endif

/*===========================================================================*/
XTVFSSTATUS ExtentFileDelete(char* fileName, int context)
/*!<
  \ Detailed Description : 
    1. If Free Space management enabled, use the extent data to gather the Stream file clusters
	   back to the Free Space data base.
	2. Build the Extent file name from the Stream file name.
	3. Delete the Extent file.
===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(ExtentFileDelete) /* automatically added */ 
	char			file_name[EMAXPATH] = "\\";
	XTVFSSTATUS		ret;
	int             ppartno = 0;
	EXTENT_FILE_BASE extent_file_base;

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: ExtentFileDelete started, StrFileName %s, context = %d\n",fileName,context);
#endif
	/* Build the Extent file name from the Stream file name */
	pc_parseppart(&ppartno, file_name, context);

#if defined(FREE_SPACE) && !defined(LOW_FREE_SPACE)
	FreeSpace( ppartno);
#endif	/* defined(FREE_SPACE) && !defined(LOW_FREE_SPACE) */

	for(extent_file_base = EXTENT_FILE_BASED_DISC, ret = 1; 
		(extent_file_base < EXTENT_FILE_BASES_COUNT) && ret;
		extent_file_base++)
	{
		ret = BuildExtFileName(fileName, file_name, extent_file_base);
		XERR_GO(XTVFS_SUCCEED == ret);
	ret = pc_unlink(file_name, context);
	}
XDEBUG_EXIT_POINT
	return ret;
}
/*===========================================================================*/
XTVFSSTATUS   SetExtHandle(xtvfsFile fileHandle, int extHandle)
{
	XDEBUG_DEFINE_FUNC(SetExtHandle) /* automatically added */ 
	PC_FILE *	pfile;
	XTVFSSTATUS ret = XTVFS_SUCCEED;

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: SetExtHandle started, StrFileHandle = %d, ExtFileMemHandle = %d\n",
		fileHandle, extHandle);
#endif
	/* If extent subsystem is not initialized yet, exit with error */
	if(!sbInitialized) {
		XDEBUG_ERROR_0(0u,"SZ@NDS : SetExtHandle:Not initialised !!!!!");
		set_errno(XTVFS_E_INIT);
		return XTVFS_E_INIT;
	}
    /* Convert the file descriptor to file structure */
	pfile = pc_fd2file(fileHandle, 0);
	if (pfile) {
		/* Write the extent file handle in the structure */
		pfile->ext_file_mem_handle = extHandle;
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: SetExtHandle finished, StrFileHandle = %d, ExtFileMemHandle = %d\n",
		fileHandle, extHandle);
#endif
	}
	else {
		XDEBUG_ERROR_0(0u,"OB@NDS : SetExtHandle : failed to get pfile !!!!!");
		ret = XTVFS_E_HANDLE;
	}
	set_errno (ret);
	return ret;
}

/*===========================================================================*/
XTVFSSTATUS GetExtHandle(xtvfsFile fileHandle, int *pextentHandle)
{
	XDEBUG_DEFINE_FUNC(GetExtHandle) /* automatically added */ 
	PC_FILE *		pfile;

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: GetExtHandle started, StrFileHandle = %d\n",fileHandle);
#endif
	/* If extent subsystem is not initialized yet, exit with error */
	if(!sbInitialized) {
		XDEBUG_ERROR_0(0u,"OB@NDS : GetExtHandle:Not initialised !!!!!");
		*pextentHandle = (xtvfsFile)WRONG_HANDLE;
		set_errno(XTVFS_E_INIT);
		return XTVFS_E_INIT;
	}
    /* Convert the file descriptor to file structure */
	pfile = pc_fd2file(fileHandle, 0);
	if(!pfile ) {
		XDEBUG_ERROR_1(0u,"SZ@NDS : GetExtHandle:wrong handle %d!!!!!", fileHandle);
		*pextentHandle = (xtvfsFile)WRONG_HANDLE;
		set_errno(XTVFS_E_HANDLE);
		return XTVFS_E_HANDLE;
	}
    /* Get the extent file handle */
	*pextentHandle = pfile->ext_file_mem_handle;
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: GetExtHandle finished, StrFileHandle = %d, ExtFileMemHandle = %d\n",
		fileHandle, *pextentHandle);
#endif
	set_errno (XTVFS_SUCCEED);
	return XTVFS_SUCCEED;
}
/*===========================================================================*/
XTVFSSTATUS	GetExtFileHandle(xtvfsFile fileHandle, xtvfsFile *pextentHandle)
{
	XDEBUG_DEFINE_FUNC(GetExtFileHandle) /* automatically added */ 
	int ExtFileMemHandle ;
	EXTENT_FILE	 *pextent_file;
	XTVFSSTATUS  ret;

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: GetExtFileHandle started, StrFileHandle = %d\n",fileHandle);
#endif    
	/* Init to wrong handle */
	*pextentHandle = (int)WRONG_HANDLE;
    /* If extent subsystem is not initialized yet, exit with error */
	if(!sbInitialized) {
		XDEBUG_ERROR_0(0u,"SZ@NDS : GetExtFileHandle:Not initialised !!!!!");
		set_errno(XTVFS_E_INIT);
		return XTVFS_E_INIT;
	}
    /* Get extent file memory handle (index to entry in the extent files pool */    
	ret = GetExtHandle(fileHandle, &ExtFileMemHandle);
	if(!ret) {
		ExtIn();
		/* Get pointer to the extent file entry */
		pextent_file = GetExtentFile(ExtFileMemHandle);
		/* Get the extent file handle (to disk) */
		*pextentHandle = pextent_file->Handle;
		ExtOut();
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: GetExtFileHandle finished, StrFileHandle = %d, ExtFileHandle = %d\n",
		fileHandle, *pextentHandle);
#endif    
	}
	else {
		XDEBUG_ERROR_0(0u,"OB@NDS : GetExtFileHandle : failed to get ExtFileMemHandle !!!!!");
	}
	set_errno (ret);
	return ret;
}

/*===========================================================================*/
/* check if the cluster is immediatly after currently recording stream */
int ExtentActive(CLUSTERTYPE cluster_no)
{
	int				i;
	EXTENT_WINDOW	*pwindow;

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: ExtentActive started, cluster_no = %u\n",cluster_no);
#endif    
	/* Pass on all the extent files in the pool, find the recording one and check its window,
		whether the given Stream cluster_no is exactly next to existing extent (last extent). */
	/* If SEPARATE_STREAM_SEMAPHORE not defined, don't use Extent semaphore, because if
		2 records are exist simultaneously, when using the Free Space manager which called
		this function, we can get a deadlock situation : The first file got the extent 
		semaphore, and wait for LOG_LPART semaphore to read or write extent tables from/to disk, 
		and the second file ask for expanding, it got the LOG_LPART semaphore, and reached to 
		ExtentActive, and now wait for the extent  semaphore !! 
		If SEPARATE_STREAM_SEMAPHORE is defined, Stream and Extent files use different
		LOG_LPART semaphores and deadlock is not possible.

	*/
#ifdef SEPARATE_STREAM_SEMAPHORE
	ExtIn();
#endif	
	for(i = 0; i < MAX_OPENED; i++) {
		/* Check if the last extnet cluster_no in the extent table in the extent windows is equal to specified cluster_no */
		pwindow = s_ExtentFilePoolMem[i].pExtentWindow;
		if(!pwindow || !s_ExtentFilePoolMem[i].bWrite) {
			continue;
		}
		if(pwindow->ExtentTable[pwindow->ExtentLast].cl_start == cluster_no) {
#ifdef SEPARATE_STREAM_SEMAPHORE
			ExtOut();
#endif 
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: ExtentActive finished and FOUND, cluster_no = %u\n",cluster_no);
#endif   
			return 1;
		}
	}
#ifdef SEPARATE_STREAM_SEMAPHORE
	ExtOut();
#endif /* SEPARATE_STREAM_SEMAPHORE*/
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: ExtentActive finished and NOT FOUND, cluster_no = %u\n",cluster_no);
#endif   
	return 0;
}
/*===========================================================================*/
/*---------------------------------------------------------------------------*/
XTVFSSTATUS GetSizeFromExtentFile(char* name,XI64* size, int context)
/*!<
  \Description:Gets the Stream file max offset from the extent file for file wich is not opened.
                Identifies the extent file by the Stream file name.  
  \Parameters: 
      \- name : in : stream file full path
      \- maxOffset : out: file max offset = 'Total Written Bytes'
      \- context : in : context, -1 means default - according to task id.
  \Returns: 
  	XTVFS_SUCCEED - success
  	XTVFS_E_SHARE - file is opened;
  	XTVFS_ERROR	  - error	
\*---------------------------------------------------------------------------*/
{
	int				ext_file_mem_handle;
	XTVFSSTATUS		stat = XTVFS_ERROR;
	CLUSTERTYPE	clusters;
	int             is_same = 0, in_ext_in = 0, b_opened = 0;
	int             ppartno;
	char			*path;
	XI64			xsectors_in_clusters;

	XDEBUG_DEFINE_FUNC(GetSizeFromExtentFile); 
	XDEBUG_APIENTER_2(0U, "StrFileName = %s, context = %d\n", name, context);
	
	  /*Get the physical partition number*/
	path = pc_parseppart( &ppartno, name, ILLEGAL_CONTEXT );
	XERR_GO(path);

	/* The stream file name is saved in the extent file structure in upper case always, 
		 so we need to use the specified file name in upper case */
	strcpy (tmpName[ppartno], name);
	pc_str2upper(tmpName[ppartno], tmpName[ppartno]);
	/* Request for extent semaphore */
	ExtIn();
	in_ext_in = 1;
	for(ext_file_mem_handle = MAX_EXT_FILE_MEM_HANDLE; 
		(ext_file_mem_handle >= MIN_EXT_FILE_MEM_HANDLE) && !is_same ; 
		ext_file_mem_handle--) {
			stat = IsOnSamePpartByName(ppartno,ext_file_mem_handle, tmpName[ppartno],&is_same);
			XERR_GO(XTVFS_SUCCEED == stat);
	}
	/* Found the related extent file ? */
	if(ext_file_mem_handle < MIN_EXT_FILE_MEM_HANDLE) {	
		/* No, open it ourselves */
		/* Release the semaphore, because the open file use it */
		ExtOut();
		in_ext_in = 0;
		stat = ExtentFileOpen(tmpName[ppartno],WFOF_ReadOnly, &ext_file_mem_handle,context);
		XERR_GO((XTVFS_SUCCEED == stat) && ext_file_mem_handle);
		b_opened = 1;
		ExtIn();
		in_ext_in = 1;
	}
	else {
		/* valid handle was decreased by one at the end of the loop above */
		ext_file_mem_handle++;
	}
	clusters = ExtentClGetMaxOffset(ext_file_mem_handle);
	/* Translate it to bytes units */
	XI64SetLong(size, 0, clusters);
	XI64SetLong(&xsectors_in_clusters, 0, g_StreamAllocationUnit);
	XI64Mul(size, size,&xsectors_in_clusters);
	XI64ShiftL(size, size, 9);
	/* If we opened the file, we also needs to close it */
	if(b_opened){
		stat = ExtentFileClose(ext_file_mem_handle);
	}
XDEBUG_EXIT_POINT
	if(in_ext_in){
		ExtOut();
	}
	XDEBUG_APIEXIT_3(0U, "StrFileName = %s, size = %s\n, stat = 0x%x\n",
	      tmpName[ppartno], XI64ToChar(size), stat);
	return stat;
}

/*===========================================================================*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-\
    / 2. Extent Manager Utilities (shared to extent components) 
	     (Prototypes are in ExtManager.h header file or in xtvfs.h)
\-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*===========================================================================*/
EXTENT_FILE* GetExtentFile(int ExtFileMemHandle)
/*!<
  \Description: Returns the pointer to the extent file entry in the extent files pool
  \Parameters:
      \- ExtFileMemHandle : in, Index to an entry in the Extent files pool, {1..MAX_OPENED}
  \Returns: Pointer to extent file entry in the Extent files pool if OK,
             WRONG_HANDLE if error.
\*---------------------------------------------------------------------------*/
{
	//check for use extent FILE handle in place of extent Memory handle
 	if(WrongExtFileMemHandle(ExtFileMemHandle)) {
		assert(!WrongExtFileMemHandle(ExtFileMemHandle));
		return ((EXTENT_FILE *)WRONG_HANDLE);
	}
	else{
		return &s_ExtentFilePoolMem[ExtFileMemHandle - MIN_EXT_FILE_MEM_HANDLE];
	}
}
/*===========================================================================*/
void ExtentWindowSetInitialised(EXTENT_WINDOW* pwindow)
/*!<
  \Description: Sets window's Initialized indication to initialized.
  \Parameters:  
	\- pwindow : in, Pointer to extent window entry in the extent windows pool
  \Returns: None.
---------------------------------------------------------------------------*/
{
	if (!pwindow || (pwindow==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert (pwindow && (pwindow!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
	} else {
		pwindow->Flags |= INITIALISED_FLAG;
	}
}
/*===========================================================================*/
void FileSizeSet(EXTENT_WINDOW *pwindow, CLUSTERTYPE size)
/*!<
  \Description: Sets the specified Stream file size (in sectors) to the FileSize field in the 
                 extent window (The size is Absolute - before any cut or divide)
  \Parameters:  
	\- pwindow : in, Pointer to extent window entry in the extent windows pool
	\- size    : in, New file size (in clusters).
  \Returns: None.
===========================================================================*/
{
	if (!pwindow || (pwindow==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert (pwindow && (pwindow!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
	}
	else {
#ifdef DEBUG
		XDBG_Printf("SZ@NDS FileSizeSet: window = %d, size = %u \n",(int)(pwindow - s_ExtentWindowPoolMem) + 1, size);
#endif
		pwindow->FileSizeCl = size;
	}
}
/*===========================================================================*/
void ExtentLastSet(EXTENT_WINDOW *pwindow, unsigned long extentLast)
/*!<
  \Description: Sets the specified extent last index in the ExtentLast field in the extent window.
  \Parameters:  
	\- pwindow    : in, Pointer to extent window entry in the extent windows pool
	\- extentLast : in, New extent last index 
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	if (!pwindow || (pwindow==(EXTENT_WINDOW*)ENTRY_ALLOCATED) || (extentLast>LAST_EXTENT_NUMBER)) {
		assert (pwindow && (pwindow!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
		assert(extentLast <= LAST_EXTENT_NUMBER);
	} else {
		pwindow->ExtentLast = extentLast;
	}
}
/*===========================================================================*/
XTVFSSTATUS BuildExtFileName(const char* fileName, char* extFileName, int extentFileBase)
/*!<
  \Description: Builds extent file path & name, based on stream file path &name
   (replace file extention .str to .ext) 
  \Parameters: 
	\- fileName    : in,  Stream file name.
	\- extFileName : out, Extent file name.
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
	char *ext;
	XTVFSSTATUS ret = XTVFS_E_ARGUMENT;
	XDEBUG_DEFINE_FUNC(BuildExtFileName);
    
    strcpy(extFileName, fileName);

	/* Find the dot (.) separation between the file name and extension, and cut the name
	   from it */
	ext = strrchr(extFileName, '.');
	/* If the dot didn't found, or the rest of the name is not .str, exit with error */
	XERR_GO(ext);
	
		*ext = 0;
	switch(extentFileBase){			
		case EXTENT_FILE_BASED_DISC:
			strcat(extFileName, ".EXT");
			break;
		case EXTENT_FILE_BASED_PARTITION:
			strcat(extFileName, ".EXN");
			break;
		case EXTENT_FILE_BASED_CLUSTER:
			strcat(extFileName, ".EXC");
			break;
		default:
			XERR_GO_P(extentFileBase, EXTENT_FILE_BASED_CLUSTER);	//should not come here, use XERR_GO_P to print extentFileBase 
	}
	ret = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	set_errno(ret);
	return ret;
}

EXTENT_WINDOW* GetFreeExtentWindow()
{
	EXTENT_WINDOW *pwindow = 0; 
	XDEBUG_DEFINE_FUNC(GetFreeExtentWindow) 
	int i = GetFreeWindow();
	XERR_GO(i);
	pwindow = GetExtentWindowFromPool(i);
XDEBUG_EXIT_POINT
	return pwindow;
	}


/*===========================================================================*/
XTVFSSTATUS OpenNewWindow(EXTENT_FILE* pextent_file, EXTENT_WINDOW** pextent_window, int context)
/*!<
  \Description: Opens new extent window when need to move from shared one (linked files).
  \Parameters:  
	\- pextent_file   : in,  Pointer to extent file entry in the extent filess pool
	\- pextent_window : out, Pointer to pointer to the new extent window entry in the extent windows pool.
	\- context        : in,  Contextn handle.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{		/* read uses the same window - open new */
	XDEBUG_DEFINE_FUNC(OpenNewWindow) /* automatically added */ 
	EXTENT_WINDOW* pwindow = pextent_file->pExtentWindow;
	XTVFSSTATUS ret = XTVFS_E_MFILE;

	*pextent_window	= GetFreeExtentWindow();
	XERR_GO(*pextent_window);
	/* Copy window parameters from linked window to new window */
	FileSizeSet(*pextent_window, FileSizeGet(pwindow));
	(*pextent_window)->TablesCount	= pwindow->TablesCount;
	if(ExtentWindowIsLooping(pwindow)){
		ExtentWindowSetLooping(*pextent_window);
	}
	/* Set new window to not initialize */
	ExtentWindowSetNotInitialised(*pextent_window);
	/* Link the new window to the extent file */
	pextent_file->pExtentWindow	= *pextent_window;
	ret = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	SetContextErr(context, ret);
	return ret;
}
/*===========================================================================*/
int SameWindow(int ExtFileMemHandle)
/*!<
  \Description: Check if the extent window of the specified extent file entrt is shared with
                one or more of the linked files. 
    \Parameters: 
		\- ExtFileMemHandle : in, Extent file memory handle (index to entry in the Extent files pool.
  \Returns: 1 - if the window is shared, 0 - if not shared.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SameWindow) /* automatically added */ 
	EXTENT_FILE* pextent_file, *plinked_file; 
	int          i, next_linked;
	int          found = 0;

    /* Check functions arguments */
	XERR_GO(!WrongExtFileMemHandle(ExtFileMemHandle)) ;
	/* Get pointer to the extent file entry in extent files pool */
	pextent_file = GetExtentFile (ExtFileMemHandle);
    /* Check if there are linked files */
	next_linked = pextent_file->LinkedNumber;
	XJMP_GO(next_linked != 0);  /* if next_linked==0, no linked list, nothing to check */	
		
	XERR_GO(!WrongExtFileMemHandle(next_linked));
    i=1;
	while ((next_linked!= ExtFileMemHandle) && (i<=MAX_LINKED)){
		plinked_file = GetExtentFile (next_linked);
		if(pextent_file->pExtentWindow == plinked_file->pExtentWindow){
			found = 1;
			break;
		} else {
			i++;
			next_linked = plinked_file->LinkedNumber;
			XERR_GO(!WrongExtFileMemHandle(next_linked));
		}
		}
	XERR_GO( (next_linked==ExtFileMemHandle) || (found) ); 
XDEBUG_EXIT_POINT
	return found;
	
}
/*===========================================================================*/
XTVFSSTATUS UpdateLinkedTablesCount(int ExtFileMemHandle, unsigned long tablesCount)
/*!<
  \Description: Updates linked files TablesCount field. 
  \Parameters:
	\- ExtFileMemHandle : in, Extent file memory handle (index to extent files pool)
	\- tablesCount      : in, New number of tables to set in TablesCount filed.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(UpdateLinkedTablesCount) /* automatically added */ 
	int            linked_num, i=1; 
	EXTENT_FILE    *plinked_file, *pextent_file;
	XTVFSSTATUS    ret=XTVFS_ERROR;

	/* Check functions arguments */
 	XERR_GO(!WrongExtFileMemHandle(ExtFileMemHandle));
	/* Get pointer to extent file entry in extent files pool */
	pextent_file = GetExtentFile (ExtFileMemHandle);
    /* Check if there are linked files */
	XERR_GO( pextent_file->LinkedNumber );
	/* There are linked files */
    linked_num = pextent_file->LinkedNumber;
	XERR_GO(!WrongExtFileMemHandle(linked_num));
    while ( (linked_num != ExtFileMemHandle) && (i<=MAX_LINKED) ){
		/* Update the TablesCount of the linked file */
		plinked_file = GetExtentFile(linked_num);
		plinked_file->pExtentWindow->TablesCount = tablesCount;
		/* Get the next linked number */
		linked_num = plinked_file->LinkedNumber;
		XERR_GO(!WrongExtFileMemHandle(linked_num));
		i++;
	}
	/* Check that linked files loop is closed */
	XERR_GO ( linked_num == ExtFileMemHandle );
	ret=XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return ret;
}
/*===========================================================================*/
/*===========================================================================*/
int GetMaxOpenedStreams(void)
/*!<
  \Description: 
  \Returns: Max number of opened stream files
\*===========================================================================*/
{
	return MAX_OPENED;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-\
    / 3. Extent Manager Internal Utilities
\-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*---------------------------------------------------------------------------*/
static int GetFreeFile(void)
/*!<
  \Description: Find free file in the files pool.
  \Parameters: None.
  \Returns: Index to free entry in the extent files pool + MIN_EXT_FILE_MEM_HANDLE.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetFreeFile) /* automatically added */ 
	int i, opened_streams_count, free_file = 0;
    OS_CLAIM_FSCRITICAL()
	/* Search in all the extent files pool, for a free file entry (pExtentWindow=0 means free) */
	for(i = MAX_EXT_FILE_MEM_HANDLE; i >= MIN_EXT_FILE_MEM_HANDLE; i--) {	//for check for use extent FILE handle in place of extent Memory handle
		if(!GetExtentFile(i )->pExtentWindow){
		GetExtentFile(i)->pExtentWindow = (EXTENT_WINDOW*)ENTRY_ALLOCATED;
			free_file = i;
			break;
		}
	}
	OS_RELEASE_FSCRITICAL()
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS GetFreeFile: %d \n", i);
#endif
	/* If more the STR_OPENED files are opened, print an alert message */
	opened_streams_count = MAX_EXT_FILE_MEM_HANDLE - i + 1;
	if( opened_streams_count > STR_OPENED ) {
		XDEBUG_ERROR_1(0u,"OB@NDS !!!!! GetFreeFile warning: %d Files opened ", opened_streams_count);
	}
	return free_file;
}
/*---------------------------------------------------------------------------*/
static void FreeExtentFile(EXTENT_FILE*	pextent_file)
/*!<
  \Description: Free an entry in the Extent files pool.
  \Parameters: 
	\- pextent_file :in, Pointer to the entry in the Extent files pool.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	OS_CLAIM_FSCRITICAL()
	memset(pextent_file, 0, sizeof(EXTENT_FILE));
	OS_RELEASE_FSCRITICAL()
}
/*---------------------------------------------------------------------------*/
static int GetFreeWindow(void)
/*!<
  \Description: Find free window in the windows pool.
  \Parameters: None.
  \Returns: Index (Extent Window Memory Handle) to free entry in the extent windows pool.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetFreeWindow) /* automatically added */ 
	int i;

	OS_CLAIM_FSCRITICAL()
	/* Search in all the extent windows pool, for a free window entry (TablesCount=0 means entry free) */
	for(i = MAX_INDEX; i > 0; i--) {
		if(!GetExtentWindowFromPool(i)->TablesCount) {
			break;
		}
	}
	/* Find a free entry ? */
	if(i) {	
		/* Yes, temporary mark as not free */
		GetExtentWindowFromPool(i)->TablesCount = (unsigned long)ENTRY_ALLOCATED;
	}
	OS_RELEASE_FSCRITICAL()
	/* If more the STR_OPENED windows are opened, print an alert message */
	if((MAX_INDEX-i) > STR_OPENED) {
		XDEBUG_ERROR_1(0u,"OB@NDS !!!!! GetFreeWindow warning: %d, Windows:opened ", MAX_INDEX - i);
	}
	return i;
}
/*---------------------------------------------------------------------------*/
#ifdef OWN_CLUSTER_BUFFER
static 
#endif
EXTENT_WINDOW* GetExtentWindowFromPool(int ExtWinMemHandle)
/*!<
  \Description: Returns the pointer to the extent window entry in the extent windows pool, 
  \Parameters:
      \- ExtWinMemHandle : in, Index to an entry in the Extent windows pool, {1..MAX_OPENED}
  \Returns: Pointer to extent window entry in the extent windows pool
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetExtentWindowFromPool)
	EXTENT_WINDOW *pExtWin = (EXTENT_WINDOW*)WRONG_HANDLE;

	XDEBUG_ASSERT(EXTENT_POOL_MEM_STATE_HIJACKED != s_ExtentPoolMemState); 
	XERR_GO(EXTENT_POOL_MEM_STATE_HIJACKED != s_ExtentPoolMemState); 
	s_ExtentPoolMemState = EXTENT_POOL_MEM_STATE_USED ; 
	XDEBUG_ASSERT((ExtWinMemHandle > 0) && (ExtWinMemHandle <= MAX_OPENED));
	XERR_GO((ExtWinMemHandle > 0) && (ExtWinMemHandle <= MAX_OPENED)); 

	pExtWin = &s_ExtentWindowPoolMem[ExtWinMemHandle-1];

XDEBUG_EXIT_POINT
	return pExtWin;
}
/*---------------------------------------------------------------------------*/
void FreeExtentWindow(EXTENT_WINDOW*	pextent_window)
/*!<
  \Description: Free an entry in the Extent windows pool.
  \Parameters: 
	\- pextent_window :in, Pointer to the entry in the Extent windows pool.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	EXTENT*	extent_table;
 	 
	OS_CLAIM_FSCRITICAL()
	extent_table = pextent_window->ExtentTable;	
	memset(pextent_window, 0, sizeof(EXTENT_WINDOW));
	memset(extent_table, 0, EXTENT_TABLE_SIZE);
	pextent_window->ExtentTable = extent_table;
	OS_RELEASE_FSCRITICAL()
}
/*---------------------------------------------------------------------------*/
static BLADE* AllocateBlade(void)
/*!<
  \Description: Allocated a free Blade from the Blades pool.
  \Parameters:  None.
  \Returns: Pointer to the allocated Blade.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AllocateBlade)
	int i;
	OS_CLAIM_FSCRITICAL()
	for(i = 0; i < MAX_BLADES_COUNT; i++)
		if(blade[i].ExtentNumber == BLADE_FREE) {
			blade[i].ExtentNumber = 0;
#ifdef XTVFS_FULL_DEBUG
			XDBG_Printf("SZ@NDS AllocateBlade: blade %d \n", i);
#endif
			OS_RELEASE_FSCRITICAL()
			return &blade[i];
		}
	OS_RELEASE_FSCRITICAL()
	XDEBUG_ERROR_0(0u," SZ@NDS!!!!! AllocateBlade: No free Blade !!!!! ");
	return (BLADE*) 0;
}
/*---------------------------------------------------------------------------*/
static void FreeBlade(BLADE* pblade)
/*!<
  \Description: Free an allocated Blade. 
  \Parameters:  
	\- pblade : in, Pointer to allocated blade.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FreeBlade) /* automatically added */ 
#ifdef DEBUG
	int i;
	/* check, that pblade is legal */
    OS_CLAIM_FSCRITICAL()
	for(i = 0; (i < MAX_BLADES_COUNT) && (&blade[i] != pblade); i++);
	OS_RELEASE_FSCRITICAL()
	XDBG_Printf("SZ@NDS FreeBlade: blade %d \n", i);
	if(i >= MAX_BLADES_COUNT) {
		XDEBUG_ERROR_1(0u," SZ@NDS!!!!! FreeBlade: wrong blade %p!!!!! ", pblade);
		return;
	}
#endif
	OS_CLAIM_FSCRITICAL()
	pblade->ExtentNumber = BLADE_FREE;
	pblade->FileOffsetCl = 0;
	OS_RELEASE_FSCRITICAL()
}
/*---------------------------------------------------------------------------*/
void FreeExtentFileResources (int ExtFileMemHandle)
/*!<
  \Description: Free all extent resources (window, blade and file), according to the 
                 file status :
				1. If there is a window, and it is not shared with linked files, free it.
				2. If there are linked files, break the links to the specified file.
				3. If there aren't linked files, if the file linked to Blade (review buffer),
				    free the Blade.
				4. Free the extent file entry.

  \Parameters:
      \- ExtFileMemHandle : in, Extent file memory handle (index to extent files pool)
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    EXTENT_FILE    *pextent_file;
	EXTENT_WINDOW  *pextent_window;
	int            bloop = 1;

   	/* Check functions arguments */
 	if(WrongExtFileMemHandle(ExtFileMemHandle)) {
		assert(!WrongExtFileMemHandle(ExtFileMemHandle));
		return;
	}
    /* Get pointers to extent file and extent window */
	pextent_file = GetExtentFile (ExtFileMemHandle);
	pextent_window = pextent_file->pExtentWindow;

	/* Is there a window allocated ? */
	if ( !((!pextent_window) || ((EXTENT_WINDOW*)ENTRY_ALLOCATED==pextent_window)) ) {
		/* Yes */
        /* Check if file was Looping (for later use) */
		bloop = ExtentWindowIsLooping (pextent_window);
		/* If window is not used by linked files, free it */
		if (!SameWindow (ExtFileMemHandle)) {
			FreeExtentWindow(pextent_window);
		}
	}
    /* Are there linked files ? */
	if (pextent_file->LinkedNumber) {
		/* Yes */
		/* Break the links to the file */
		ExtentBreakLinksTo (ExtFileMemHandle);
	}
	else {
		/* No linked files (single opened) */
		/* If a review buffer (Blade was allocated), needs to free the Blade */
		if ( bloop && pextent_file->pCuttingEdge ) {
			FileOffsetSet (pextent_file, 0,0);
			FreeBlade (pextent_file->pCuttingEdge);
		}
	}
	/* Free the extent file entry */
	FreeExtentFile(pextent_file);
	
	return;
}
/*---------------------------------------------------------------------------*/
void FileOffsetSet(EXTENT_FILE *pfile, CLUSTERTYPE offset, int extentNumber)
/*!<
  \Description: Sets the Blade fields (assuming Blade is exist)
  \Parameters:  
	\- pfile        : in, Pointer to extent file entry in the extent files pool
	\- offset       : in, The new start offset of the file
	\- extentNumber : in, The new start extent number of the file
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FileOffsetSet);
	XERR_AB(pfile);
	XERR_AB(pfile->pCuttingEdge);
	
		pfile->pCuttingEdge->FileOffsetCl = offset;
		pfile->pCuttingEdge->ExtentNumber = extentNumber;
XDEBUG_EXIT_POINT
	return ;
}
/*---------------------------------------------------------------------------*/
CLUSTERTYPE FileOffsetGet(EXTENT_FILE *pfile)
/*!<
  \Description: Gets file start offset  
  \Parameters:  
	\- pfile        : in, Pointer to extent file entry in the extent files pool
  \Returns: File's start offset (in clusters).
\*---------------------------------------------------------------------------*/
{
	CLUSTERTYPE offset = 0;
	if(pfile && pfile->pCuttingEdge) {
		offset = pfile->pCuttingEdge->FileOffsetCl;
	}
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS FileOffsetGet: pfile = %d, size = %u \n",(int)(pfile - s_ExtentFilePoolMem) + 1, offset);
#endif
	return offset;
}
/*---------------------------------------------------------------------------*/
static int ExtentWindowIsLooping(EXTENT_WINDOW* pwindow)
/*!<
  \Description: Returns window's Looping indication  
  \Parameters:  
	\- pwindow : in, Pointer to extent window entry in the extent windows pool
  \Returns: 0 - if not Looping, other - if Looping. 
\*---------------------------------------------------------------------------*/
{
	if (!pwindow || (pwindow==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert (pwindow && (pwindow!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
		return 0;
	} else {
		return (int)(pwindow->Flags & LOOPING_FLAG);
	}
}
/*---------------------------------------------------------------------------*/
static void ExtentWindowSetLooping(EXTENT_WINDOW* pwindow)
/*!<
  \Description: Sets window's Looping indication to TRUE.
  \Parameters:  
	\- pwindow : in, Pointer to extent window entry in the extent windows pool
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	if (!pwindow || (pwindow==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert (pwindow && (pwindow!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
 	} else {
		pwindow->Flags |= LOOPING_FLAG;
 	}
	return;
}
/*---------------------------------------------------------------------------*/
static int ExtentWindowIsInitialised(EXTENT_WINDOW* pwindow)
/*!<
  \Description: Returns window's Initialized indication.
  \Parameters:  
	\- pwindow : in, Pointer to extent window entry in the extent windows pool
  \Returns: 0 - not initialized, other - initialized.
\*---------------------------------------------------------------------------*/
{
    if (!pwindow || (pwindow==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert (pwindow && (pwindow!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
		return 0;
	} 	else {
		return (int)(pwindow->Flags & INITIALISED_FLAG);
	}
}
/*---------------------------------------------------------------------------*/
static void ExtentWindowSetNotInitialised(EXTENT_WINDOW* pwindow)
/*!<
  \Description: Sets window's Initialized indication to not initialized.
  \Parameters:  
	\- pwindow : in, Pointer to extent window entry in the extent windows pool
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	if (!pwindow || (pwindow==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert (pwindow && (pwindow!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
	} else {
		pwindow->Flags &= ~INITIALISED_FLAG;
	}
	return;
}

/* 
	Search for the relevant extent 
	precondition: (clOffset>= min_offset_current_table) && (clOffset<max_offset_current_table)
	max_offset_current_table = ExtentTable[ExtentLast], so we could start search from ExtentLast - 1
*/ 
static void ExtentGetFromTable(
				const EXTENT_FILE* 		pextent_file, 
				const EXTENT_WINDOW* 	pextent_window,
				XULONG 					min_extent_index, 
				CLUSTERTYPE 			clOffset, 			
				int* 					pcurrentExtent, 
				CLUSTERTYPE 			*psize,
				CLUSTERTYPE 			*pcluster, 
				CLUSTERTYPE 			*pNextCluster
				)
{
	XULONG extent_index;
	XULONG extent_offset;
	for (extent_index = pextent_window->ExtentLast - 1;
			extent_index >= min_extent_index; extent_index--) 
	{
		extent_offset = pextent_window->ExtentTable[extent_index].cl_offset;
		if (clOffset >= extent_offset){
			/* Calculate the required outputs */
			*pcurrentExtent = (int) extent_index;
			*psize = pextent_window->ExtentTable[extent_index + 1].cl_offset - clOffset;
			*pcluster = pextent_window->ExtentTable[extent_index].cl_start + (clOffset - extent_offset);
			// the last extent of the extent file doesn't represent the stream - don't use it 
			if((extent_index < pextent_window->ExtentLast - 1) ||
				((pextent_window->TablesCount - 1) > pextent_window->TableNumber))
			{				
				*pNextCluster = pextent_window->ExtentTable[extent_index + 1].cl_start;
			}
			break;
		}
	}
}

/* 
	Figure out which is the next table we need to search in, and get it.
	after succesfull return the file extent window will be changed and 
	should be reevaluated
*/
static XTVFSSTATUS ExtentGetNextTable(
		CLUSTERTYPE 	clOffset, 
		int 			extFileMemHandle,
		EXTENT_WINDOW* 	pextentWindow, 			// in, should be recalculated after succesfull return
		int				*direction,
		int 			context 
		)
{
	int next_table, new_direction;
	XTVFSSTATUS ret = XTVFS_ERROR;
	CLUSTERTYPE max_offset_current_table;
	XDEBUG_DEFINE_FUNC(ExtentGetWithoutLock)
	
	max_offset_current_table = pextentWindow->ExtentTable[pextentWindow->ExtentLast].cl_offset;
	next_table = (int) pextentWindow->TableNumber;
	/* If required clOffset is bigger than the last extent element offset, we need
	 the next table, else we need the previous table */
	new_direction = clOffset >= max_offset_current_table ? 1 : -1;
	XERR_GO(new_direction != -(*direction)); /* to prevent endless loop */
	*direction = new_direction;
	next_table += *direction;
	/* Check that we not exceeds the tables boundaries */
	XERR_CHECK_RAISE(next_table < (int) pextentWindow->TablesCount,	ret, XTVFS_E_EOF);
	XERR_CHECK_RAISE(next_table >= 0,	ret, XTVFS_E_BOF);
	ret = ExtentGetTable(extFileMemHandle, next_table, context);
XDEBUG_EXIT_POINT
	return ret;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS ExtentGetWithoutLock(int extFileMemHandle, CLUSTERTYPE clOffset, CLUSTERTYPE* psize,
				 int* pcurrentExtent, CLUSTERTYPE *pcluster, CLUSTERTYPE *pNextCluster, int context)
/*!<
  \Description: Gets the lba address, extent number and size of extent (from offset till the end of
                 the extent) of a given offset in the Stream file.
				1. Validate functions argument (extFileMemHandle).
				2. Validate that requested offset is within the file boundaries (more than minimum
				    offset and till the file size (plus minimal offset).
				3. Get minimum offset and maximum offset of current table.
				   Minimum offset - basically from the first extent element of the table, but if 
				    this is the first table, than its according to the Blade.
				   Maximum offset - the offset of the last extent (ExtentLast).
				4. If the required offset is bigger of equal than the minimum offset and less than
				    the maximum offset, we are in the correct table.
					(we demand less than the last extent offset, because we need also the next element
					 to calculate the size, so we prefare the next table).
				5. If we are in the correct table, calculate the outputs :
				   pcluster = ExtTable[x].cl_start + (clOffset-ExtTable[x].cl_offset)
				   pcurrentExtent = x
				   psize = ExtTable[x+1].cl_offset-clOffset
				   and exit.
				6. If not in the correct table :
				   If we are in the Last table and in the last extent element, the 
					calculation is different :
				   pcluster = ExtTable[ExtentLast].cl_start + (clOffset-ExtTable[ExtentLast].cl_offset)
				   pcurrentExtent = ExtentLast
				   psize = FileSize - clOffset.
                   and exit.
                7. We need other table. According to the required clOffset, check if needs
				    the next table or the previous one.
			    8. Validate that the table should exist, and get it (from linked files or from disk).
				9. Go to step 3.

                VERY IMPORTANT : After calling to this routine, you MUST refresh the pointer
				  to the extent window  !!!!!


  \Parameters:
	\- extFileMemHandle : in,  Extent file memory handle (index to extent files pool)
	\- clOffset        : in,  Offset in file (in sectors) to search for.
	\- psize            : out, Size of contiguous block found.
	\- pcurrentExtent   : out, The nearest extent element number (in the current table) that its 
	                            offset is smaller or equal to the specified offset.
	\- pcluster             : out, LBA address of the specified offset.
	\- pNextCluster         : out, LBA address of the next extent. used to determine fptr_block
	                           value when reading inside a stream (DMA operations).
	\- context          : in,  Context handle.
  \Returns: XTVFS_SUCCEED if OK, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ExtentGetWithoutLock) /* automatically added */ 
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window = 0;
	XTVFSSTATUS		ret = XTVFS_ERROR;
	CLUSTERTYPE     min_offset;					/* Minimum offset of the Stream file */
	CLUSTERTYPE     max_offset;					/* Maximum offset of the Stream file */
	CLUSTERTYPE     min_offset_current_table;	/* Min offset of the Str file in the current Ext table */
	CLUSTERTYPE     max_offset_current_table;	/* Max offset of the Str file in the current Ext table */
	XULONG          min_extent_index;			/* Min Ext table index allowed for the current table */
	int				direction = 0;				/* next_table = current_table + direction */
	int				is_table_found = 0;
	/* default value */
	*pNextCluster = (CLUSTERTYPE) -1;
	*pcluster = 0;
	*psize = 0;
	*pcurrentExtent = 0;

	XERR_CHECK_RAISE(!WrongExtFileMemHandle(extFileMemHandle), ret, XTVFS_E_ARGUMENT);
	pextent_file	= GetExtentFile(extFileMemHandle);
	XERR_GO(pextent_file);
	pextent_window	= pextent_file->pExtentWindow;
	XERR_GO(pextent_file->pExtentWindow);
	XERR_GO(pextent_file->pExtentWindow != (EXTENT_WINDOW*)ENTRY_ALLOCATED);

	min_offset = FileOffsetGet (pextent_file);
	max_offset = FileSizeGet(pextent_window);
	XERR_CHECK_RAISE(clOffset >= min_offset, ret, XTVFS_E_BOF);
	XERR_CHECK_RAISE_S(clOffset < max_offset, ret, XTVFS_E_EOF);
		/* Find the table that include the required offset : 
		1. It is smaller than the offset of the last extent element in the table.
		2. It is bigger than the offset of the first extent element in the table.
		We start searching from the current table, and continue searching forward or backward,
	    regarding to the offset required.
		Note : To calculate the outputs needed, we need also the next extent element.
		So if the required offset is within the last extent element, we need the next table .
		
		Two extreme situations to notice : 
		 1. The requested offset is within the first extent of the Stream file (especially after cut).
		 2. The requested offset is within the last extent of the Stream file.  */

	while(!is_table_found) {
		if ( (pextent_window->TableNumber == 0) && (pextent_file->pCuttingEdge) ) {
			min_offset_current_table = min_offset;
			min_extent_index = pextent_file->pCuttingEdge->ExtentNumber;
		} else {
			min_offset_current_table = pextent_window->ExtentTable[0].cl_offset;
			min_extent_index = 0;
		}
		max_offset_current_table = pextent_window->ExtentTable[pextent_window->ExtentLast].cl_offset;
		if ( (clOffset>= min_offset_current_table) && (clOffset<max_offset_current_table) ) {	//required offset is within the current table
			is_table_found = 1;
			ExtentGetFromTable(pextent_file, pextent_window, min_extent_index, clOffset,  
            		 pcurrentExtent, psize, pcluster, pNextCluster);
			ret = XTVFS_SUCCEED;
		} else {	/* No, the required offset is not within the current table. */	
			ret = ExtentGetNextTable(clOffset, extFileMemHandle, pextent_window,
					 &direction, context);
			XERR_GO(XTVFS_SUCCEED == ret);
			pextent_window = pextent_file->pExtentWindow;
		}
	};
XDEBUG_EXIT_POINT
	SetContextErr(context,ret);
	return ret;
}



static XTVFSSTATUS ExtentReadFileInit(int ExtFileMemHandle)
  /*!<
	\Description: Build the extent data in the first open of an extent file. 
				  Before entering :
				  1. An extent file entry must be allocated.
				  2. An extent window entry must be allocated.
				  3. The extent file must be opened.
  
				  Gets from extent file : Blade data, TablesCount, FileSize, Last extent of the last table, last table number

				  When leaving the function, the last extent table from the file will be 
				   in the window !!.
	\Parameters:  
	  \- ExtFileMemHandle : in, Extent file memory handle (index to extent file entry in the extent files pool)
	\Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
	int				tableSizeInBytes = 0;
	int 			numExtentsInTable = 0;
	int				lastExtentIndex = 0;
	EXTENT_FILE*	pextent_file;
	xtvfsFile		handle;
	EXTENT_WINDOW*	pextent_window = 0;
	XTVFSSTATUS		stat = XTVFS_ERROR;
	XI64			xsize, offset;
	XULONG			size; 
	CLUSTERTYPE		last_cluster_number;
	long			high;
	XDEBUG_DEFINE_FUNC(ExtentReadFileInit); 

	XDEBUG_LOW_REPORT_0(0u,"started" ); 

	/* Check validity of extent file memory handle */
	XERR_AB (!WrongExtFileMemHandle(ExtFileMemHandle)); 

	/* Get extent file pointer */
	pextent_file = GetExtentFile(ExtFileMemHandle);
	/* Get extent file handle (on disk) */
	handle = pextent_file->Handle;
	/* Get extent window pointer */
	pextent_window = pextent_file->pExtentWindow;
	XERR_AB (pextent_window && (pextent_window!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));

	XI64SetLong(&offset, 0, 0);	
	ExtentWindowSetLooping(pextent_window);

	/* extent file size parameters */
	stat = GetSizeWithoutLoc(handle, &xsize);
	XERR_GO(stat == XTVFS_SUCCEED);
	XI64GetLong(&xsize, &high, &size);
	if(size > 0) { size--;}
	last_cluster_number = size  / CLUSTER_SIZE;
	pextent_window->TablesCount = last_cluster_number + 1UL;
	
	/* Go to the start of the extent file */
	stat = po_lseek(handle, &offset, PSEEK_SET, 0);
	XERR_GO(stat == XTVFS_SUCCEED);
	
	/* get data from the first table */
	stat = ExtentTableRead(pextent_file, pextent_window->ExtentTable, EXTENT_TABLE_SIZE, &tableSizeInBytes);
	XERR_GO(stat == XTVFS_SUCCEED);
	numExtentsInTable =  (tableSizeInBytes/EXTENT_SIZE);
	if(numExtentsInTable > 1){ /* 0 could be, 1 should not be. in both cases we consider the file empty */ 
		lastExtentIndex = numExtentsInTable - 1; 
		ExtentLastSet(pextent_window, lastExtentIndex);
		stat = SetBladeFromTable(ExtFileMemHandle);
		XERR_GO(stat == XTVFS_SUCCEED);

		/* get data from the Last table */
		if(last_cluster_number > 0){
			XI64SetLong(&offset, high, last_cluster_number * CLUSTER_SIZE);
			po_lseek(handle, &offset, PSEEK_SET, NULL);
			stat = ExtentTableRead(pextent_file, pextent_window->ExtentTable, EXTENT_TABLE_SIZE, &tableSizeInBytes);
			XERR_GO(stat == XTVFS_SUCCEED);
			numExtentsInTable =  (tableSizeInBytes/EXTENT_SIZE);
			lastExtentIndex = (numExtentsInTable == 0) ? 0 : numExtentsInTable - 1; 
		}
		/* Set the file size */
		ExtentLastSet(pextent_window, lastExtentIndex);
		FileSizeSet(pextent_window, pextent_window->ExtentTable[lastExtentIndex].cl_offset);
	} else { /* it is the first openning of the extent file, so pCuttingEdge = 0 */ 
		BLADE* pblade = AllocateBlade();
		XERR_GO(pblade != NULL);
		pextent_file->pCuttingEdge = pblade;
		if(numExtentsInTable == 1) {
			XDEBUG_WARNING_2(0u,"numExtentsInTable == 1 ! ExtFileMemHandle = %d, tableSizeInBytes = %d Pretending file to be empty", ExtFileMemHandle, tableSizeInBytes);
		}		
		FileSizeSet(pextent_window, 0);
		FileOffsetSet(pextent_file, 0, 0);
		ExtentLastSet(pextent_window, 0);
	}
	/* Set table number to the last one */
	pextent_window->TableNumber = pextent_window->TablesCount - 1;
	ExtentWindowSetInitialised(pextent_window);
	stat = ExtentTableCheck(pextent_window);
	XERR_GO(XTVFS_SUCCEED == stat);
	stat = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u,"finisheded, stat = 0x%x", stat); 
	return stat;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS GetExtentWindowFromDisk (int ExtFileMemHandle, unsigned long table_number)
/*!<
  \Description: Read a specified table from the extent file on disk to the extent window pointed
                from the extent file memory handle.

				Note : !!! If a table was written to the extent file, it means it has at least 2 extent
				        elements in it (the last element from the previous table and a new element).
                
  \Parameters: 
	\- ExtFileMemHandle : in, Extent file memory handle (index to entry in the Extent files pool.
	\- table_number     : in, Reuqired table number.
  \Returns: Pointer to extent window if found, 0 - if not found.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetExtentWindowFromDisk) /* automatically added */ 
	EXTENT_FILE   *pextent_file;
	EXTENT_WINDOW *pextent_window;
	XI64          offset, offset1;
	XTVFSSTATUS   ret;
	int           read;
	xtvfsFile     phandle;

 	if(WrongExtFileMemHandle(ExtFileMemHandle)) {
		assert(!WrongExtFileMemHandle(ExtFileMemHandle));
		return (XTVFS_ERROR);
	}
	pextent_file = GetExtentFile(ExtFileMemHandle);
	pextent_window = pextent_file->pExtentWindow;
	if (!pextent_window || (pextent_window==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert (pextent_window && (pextent_window!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
		return XTVFS_ERROR;
	}
    /* Check arguments */
	if ((table_number >= pextent_window->TablesCount)){
		XDEBUG_ERROR_1(0u,"OB@NDS !!!!! GetExtentWindowFromDisk : wrong required extent table number : %lu", table_number);
		return (XTVFS_E_ARGUMENT);
	}
   /* Calculate the offset of the required table in the extent file */
	XI64SetLong(&offset, 0, table_number * EXTENT_TABLE_SIZE);
	/* Move the extent file pointer to the calculated offset */
	phandle = pextent_file->Handle;
	ret = po_lseek(phandle, &offset, PSEEK_SET, &offset1);
	if(ret) {
		XDEBUG_ERROR_0(0u,"OB@NDS !!!!! GetExtentWindowFromDisk : can't move file pointer ");
		return (ret);
	}
	/* Read the required extent table from the extent file */
	ret = ExtentTableRead(pextent_file, pextent_window->ExtentTable, EXTENT_TABLE_SIZE, &read);
	if(ret || (0xffff == read)) {
		XDEBUG_ERROR_2(0u,"OB@NDS !!!!! GetExtentWindowFromDisk : Error when reading extent table %lu from file %d ",table_number,phandle);
		return (XTVFS_ERROR);
	}
	if (!read){
		XDEBUG_WARNING_0(0u,"OB@NDS : GetExtentWindowFromDisk : 0 bytes were read !!!");
		/* For later to set ExtentLast = 0 */
		read = 1;
	}
    /* Update window's table number */
	pextent_window->TableNumber = table_number;
	pextent_window->ExtentLast = (unsigned long) (((unsigned long)read)-1)/EXTENT_SIZE;
	ret = ExtentTableCheck(pextent_window);
	XERR_GO(XTVFS_SUCCEED == ret);
XDEBUG_EXIT_POINT
	return (ret);
}

static void  SetFromLinked( EXTENT_FILE *plinkedExtentFile,  EXTENT_FILE *pextentFile)
{
	PC_FILE 		*pfile, *plinked_file;
	XDEBUG_DEFINE_FUNC(SetFromLinked); 
	pextentFile->pExtentWindow = plinkedExtentFile ->pExtentWindow;
	pfile = pc_fd2file(pextentFile -> Handle, 0);
	plinked_file = pc_fd2file(plinkedExtentFile -> Handle, 0);
	if(pfile->fptr_cluster != plinked_file->fptr_cluster){
		XDEBUG_WARNING_2(01U,"changing fptr_cluster from %lu to %lu",pfile->fptr_cluster, plinked_file->fptr_cluster);
		pfile->fptr_cluster = plinked_file->fptr_cluster;
		pfile->fptr_block= plinked_file->fptr_block;
		pfile->fptr = plinked_file->fptr;
		pfile->at_eof = plinked_file->at_eof;
		pfile->fptr_range = -1;
	}
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS ExtentGetTable (int ExtFileMemHandle, int ExtentTableNumber, int context)
/*!<
  \Description: Get the extent table specified {0..(TablesCount-1)}.
                1. In case of linked windows : 
				    a. If the table is in one of the windows of the linked files, reuse it.
					b. If not : allocate a new window, Copy the neccesary data from the linked file 
				        window, and read the last table from the disk.
				2. In case of no linked file :
				    a. If it is the first time (if no window linked to the file) :
					     1. Allocate a new window.
						 2. Read the whole extent file from the disk, and init all the extent 
						    management data.
					b. Check if the requested window is by chance the current window.
					c. If not, read the requested window from the disk.
					d. In case of failure, the window is freed.

               VERY IMPORTANT : After calling to this routine, you MUST refresh the pointer
			        	         to the extent window  !!!!!


  \Parameters:
	\- ExtFileMemHandle  : in, Handle (index) of the current file entry in the extent files pool 
	                           in the Extent files pool. 
	\- ExtentTableNumber : in, Required table number, {0..(TablesCount-1)}.
	                           0                 = The first table.
							   (TablesCount-1)   = The last table.

	                           Special tables number :
                               EXTENT_ANY_TABLE  = Any table.
							   EXTENT_LAST_TABLE = Last table (not know the exact number)
	\- context           : in, Context handle.


  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
    EXTENT_WINDOW  *pwindow=0;
	EXTENT_FILE    *pextent_file, *plinked_extent_file = 0;
	XTVFSSTATUS    ret=XTVFS_SUCCEED;
	int            ExtWinMemHandle;
	unsigned long start_time, end_time;
	XDEBUG_DEFINE_FUNC(ExtentGetTable); 
	
	XDEBUG_LOW_REPORT_2(0u,"started ExtFileMemHandle = %d,  ExtentTableNumber = %d", ExtFileMemHandle, ExtentTableNumber);
	start_time = X_NDS_OS_Get_Time_In_Ticks();
    /* Check functions arguments */
 	if(WrongExtFileMemHandle(ExtFileMemHandle)) {
		assert(!WrongExtFileMemHandle(ExtFileMemHandle));
		return XTVFS_ERROR;
	}

	pextent_file = GetExtentFile(ExtFileMemHandle);
	/* Is there a linked files ? */
	if(pextent_file->LinkedNumber) {
		/* Yes. 
		   We can reuse one of the linked files' windows, if one of them has the required table */
		/* Translate the required table number if needed */
		if (EXTENT_ANY_TABLE == ExtentTableNumber) {
			/* Take the first linked file's window */
			ExtentTableNumber = (int)((GetExtentFile(pextent_file->LinkedNumber))->pExtentWindow)->TableNumber ;
		} else if (EXTENT_LAST_TABLE == ExtentTableNumber) {
			/* need the last table */
			ExtentTableNumber = (int)((GetExtentFile(pextent_file->LinkedNumber))->pExtentWindow)->TablesCount - 1;
		}
		/* Search the required window in the linked files' windows */
        ret = SearchLinkedFiles4Window (ExtFileMemHandle, ExtentTableNumber, &pwindow, &plinked_extent_file);
		if (XTVFS_SUCCEED != ret) {
			/* Search failed. No window is available. Exit with error */
			XDEBUG_ERROR_2(0u,"OB@NDS ExtentGetTable : failure while searching window number %d in linked files, file %d !!!!!",
				ExtentTableNumber,ExtFileMemHandle);
			return (ret);
		}
		/* Found the reuired window ? */
        if (pwindow) {
			/* Yes. Before link the found window to the file, check if the current window of the
			   file is not shared and free it */
			if (!SameWindow(ExtFileMemHandle)) {
				FreeExtentWindow(pextent_file->pExtentWindow);
			}
			/* And link the found window to the file */
			SetFromLinked(plinked_extent_file, pextent_file);
			XDEBUG_HIGH_REPORT_3(0u,"Use Linked_window:pExtentWindow = %p, ExtentTable[0].cl_offset = %lu , ExtentTable[pwindow->ExtentLast].cl_offset = %lu\n ", 
					pwindow, pwindow->ExtentTable[0].cl_offset , pwindow->ExtentTable[pwindow->ExtentLast].cl_offset);
			return (ret);
		}
		/* Not found the reuqired window within the linked files. */
		/* Check if the current used window is shared with other file */
        if(SameWindow(ExtFileMemHandle)) {
			/* The current window is shread. Needs to allocate a new window */
			ret = OpenNewWindow(pextent_file, &pwindow, context);
			if (XTVFS_SUCCEED != ret) {
				XDEBUG_ERROR_1(0u,"OB@NDS ExtentGetTable : failed to open new window, there are linked files, file %d !!!!!",
					ExtFileMemHandle);
				return (ret);
			}
		}
		/* We have available window */
        ret = GetExtentWindowFromDisk (ExtFileMemHandle, ExtentTableNumber);
		/* Fresh window pointer */
		pwindow = pextent_file->pExtentWindow;
		if (XTVFS_SUCCEED != ret) {
			XDEBUG_ERROR_2(0u,"OB@NDS ExtentGetTable : failed to read table number %d from the disk, extent file %d  !!!!!",
				ExtentTableNumber,ExtFileMemHandle);
			FreeExtentWindow(pwindow);
			pextent_file->pExtentWindow = (EXTENT_WINDOW *)ENTRY_ALLOCATED;
			return (ret);
		}
		ExtentWindowSetInitialised(pwindow);
	}
	else {
		/* Not linked files. 
		   If there is no extent window (meaning we in the the file opening process), we first 
		   need to allocate window, and construct all the extent management data from the file (by 
		   reading all the tables from the disk).
		   Than we can go and get the required extent table */
		/* Is in opening process ? */
		if ((!pextent_file->pExtentWindow) || ((EXTENT_WINDOW *)ENTRY_ALLOCATED==pextent_file->pExtentWindow) ){
			/* Yes, Allocate a new window */
			ExtWinMemHandle = GetFreeWindow();
			if (!ExtWinMemHandle){
				XDEBUG_ERROR_0(0u,"OB@NDS !!!!! ExtentGetTable : out of extent window resource !!!!!");
				return (XTVFS_E_MFILE);
			}
			pwindow = GetExtentWindowFromPool (ExtWinMemHandle);
			/* Linked the new window to the extent file */
			pextent_file->pExtentWindow = pwindow;
			/* Mark the window as not initialized */
			ExtentWindowSetNotInitialised(pwindow);
			/* Pass through the extent file on disk, and build the all extent database.
			   By default, the window will be with the last extent table on disk.
			   This function is also initialized the window */
			ret = ExtentReadFileInit(ExtFileMemHandle);
			if (XTVFS_SUCCEED != ret) {
#ifdef DEBUG
				XDEBUG_ERROR_1(0u,"OB@NDS ExtentGetTable : new window - failed to init from file on disk, file %d !!!!!",
					ExtFileMemHandle);
#endif
				FreeExtentWindow(pwindow);
				pextent_file->pExtentWindow = (EXTENT_WINDOW *)ENTRY_ALLOCATED;
				return (ret);
			}
		}
		/* Before going to the disk, check that the requested table is not, by chance, matched the 
		   current table */
		pwindow = pextent_file->pExtentWindow;
		if (EXTENT_LAST_TABLE == ExtentTableNumber) {
			ExtentTableNumber = (int)pextent_file->pExtentWindow->TablesCount - 1;
		}
		if ((EXTENT_ANY_TABLE == ExtentTableNumber) || ((unsigned int)ExtentTableNumber == pwindow->TableNumber) ){
			return (ret);
		}
			
		/* No, the requested table is not by chance the current one. 
		   Get it from the the disk */
		ret = GetExtentWindowFromDisk (ExtFileMemHandle, ExtentTableNumber);
		if (XTVFS_SUCCEED != ret) {
			XDEBUG_ERROR_2(0u,"OB@NDS ExtentGetTable : failed to read table number %d from the disk (after init), extent file %d  !!!!!",
				ExtentTableNumber,ExtFileMemHandle);
			FreeExtentWindow(pwindow);
			pextent_file->pExtentWindow = (EXTENT_WINDOW *)ENTRY_ALLOCATED;
		}
	}
	end_time = X_NDS_OS_Get_Time_In_Ticks();
	XDEBUG_LOW_REPORT_1(0u,"finished ret = 0x%x", ret);

	if((end_time - start_time) >= X_NDS_OS_Time_Tick_Per_Sec())
	{
		XDEBUG_ERROR_2(0U, "total time = %lu, Tick_Per_Sec = %lu",
			end_time - start_time,  X_NDS_OS_Time_Tick_Per_Sec());
	}
	return (ret);
	
}
/*---------------------------------------------------------------------------*/
XTVFSSTATUS ExtentWriteTableToDisk(int ExtFileMemHandle)
/*!<
  \Description: Writes the Extent table of the specified file, from memory to the extent file on disk.
                (No need to update the linked files TablesCount, because if this is not the last 
				table, there isn't any problem, if it is the last table, when opened it in the
				memory, the TablesCount of linked files was updated (because even this is a table
				only in memory, it is still exist, and anyway will be flushed to the disk when
				closing the file).
  \Parameters:
	\- ExtFileMemHandle : in, Extent file memory handle (index to an entry in the extent files pool)
  \Returns: XTVFS_SUCCEED if OK, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ExtentWriteTableToDisk) /* automatically added */ 
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window;
	XTVFSSTATUS		ret;
	int				written;
	XI64			offset;
	word 			aligned_numbytes_to_write, numbytes_to_write;

   	/* Check functions arguments */
 	if(WrongExtFileMemHandle(ExtFileMemHandle)) {
		assert(!WrongExtFileMemHandle(ExtFileMemHandle));
		return XTVFS_ERROR;
	}
	/* Get pointer to the extent file entry in the extent files pool */
	pextent_file	= GetExtentFile(ExtFileMemHandle);
	/* Get pointer to the extent file window in the extent windows pool */
	pextent_window	= pextent_file->pExtentWindow;
	/* If for some reason there is no window, exit with error */
	if ( (!pextent_window) || ((EXTENT_WINDOW *)ENTRY_ALLOCATED == pextent_window)){
#ifdef ENABLE_LP64_SUPPORT 
                XDEBUG_ERROR_2(0u,"OB@NDS : ExtentWriteTableToDisk : No extent window, file %d, window %ld !!!!!",ExtFileMemHandle, (intptr_t)pextent_window);
#else
		XDEBUG_ERROR_2(0u,"OB@NDS : ExtentWriteTableToDisk : No extent window, file %d, window %d !!!!!",ExtFileMemHandle, (int)pextent_window);
#endif
		return XTVFS_ERROR;
	}
#ifdef DEBUG
	XDBG_Printf("\n SZ@NDS ExtentWriteTableToDisk: ExtFileMemHandle %d Size = %d\n",ExtFileMemHandle, (pextent_window->ExtentLast + 1) * EXTENT_SIZE);
#endif
	/* Prepare to write the extent table to disk */
    /* Calculate the size of all the extent tables till the last one */
	XI64SetLong(&offset, 0, pextent_window->TableNumber * EXTENT_TABLE_SIZE);
	/* Move the file pointer to that offset */
	ret = po_lseek(pextent_file->Handle, &offset , XFS_SEEK_MODE_SET, 0);
	/* Write the last extent table (only till ExtentLast element) to the disk */
	numbytes_to_write = (word)(pextent_window->ExtentLast + 1) * EXTENT_SIZE;
	aligned_numbytes_to_write = ((numbytes_to_write + 4095) / 4096) * 4096; 	/* Extent write should be 4k aligned */
	ret = ExtentTableCheck(pextent_window);
	XERR_GO(XTVFS_SUCCEED == ret);
	ret = ExtentTableWrite(pextent_file, &pextent_window->ExtentTable[0].cl_offset, aligned_numbytes_to_write,
						   numbytes_to_write, &written);
	if(!ret) {
		if(!written) {
			ret = XTVFS_ERROR;
			XDBG_Printf(" SZ@NDS ExtentWriteTableToDisk: ExtFileMemHandle  %d Size = %d\n",ExtFileMemHandle, (pextent_window->ExtentLast + 1) * EXTENT_SIZE);
			XDBG_Printf("  ExtentWriteTableToDisk:pextent_window->ExtentLast = %d\n", pextent_window->ExtentLast);
		}
	}
#ifdef XTVFS_FULL_DEBUG
	else {
		XDBG_Printf(" SZ@NDS ExtentWriteTableToDisk:ret = 0x%x ExtFileMemHandle %d Size = %d\n",
					ret,ExtFileMemHandle, (pextent_window->ExtentLast + 1) * EXTENT_SIZE);
		XDBG_Printf(" SZ@NDS   ExtentWriteTableToDisk:pextent_window->ExtentLast = %d\n", pextent_window->ExtentLast);
	}
#endif
	
XDEBUG_EXIT_POINT
	return ret;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS SetBladeFromTable(int ExtFileMemHandle)
/*!<
  \Description: Set the Blade data from table (the first extent table).

  \Parameters:
	\- ExtFileMemHandle : in, Extent file memory handle (index to extent files pool)
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
	EXTENT_FILE*    pextent_file;
	EXTENT_WINDOW*	pextent_window = 0;
	int             i;
	XDEBUG_DEFINE_FUNC(SetBladeFromTable); 

	/* Check functions arguments */
 	if(WrongExtFileMemHandle(ExtFileMemHandle)) {
		assert(!WrongExtFileMemHandle(ExtFileMemHandle));
		return XTVFS_ERROR;
	}
	pextent_file = GetExtentFile(ExtFileMemHandle);
	/* Validate there is extent window pointer */
	pextent_window = pextent_file->pExtentWindow;
	if((!pextent_window) || (pextent_window==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert(pextent_window && (pextent_window!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
		return XTVFS_ERROR;
	}
	/* Set Looping flag in the extent window */
	ExtentWindowSetLooping(pextent_window);
	/* If a Blade wasn't allocte before, allocate it now */
	if (!pextent_file->pCuttingEdge){
		pextent_file->pCuttingEdge = AllocateBlade();
		if(!pextent_file->pCuttingEdge) {
			XDEBUG_ERROR_1(0u," SZ@NDS !!!!!SetBladeFromTable( %s ): failed to allocate blade !!!!!", pextent_file->Name);
			return XTVFS_ERROR;
		} else {
			XDEBUG_LOW_REPORT_2(0U, "pextent_file = 0x%p pCuttingEdge = 0x%p",
				pextent_file, pextent_file->pCuttingEdge);
		}
	}
	/* Find the Blade extent number (if there is one) */
	if (!pextent_window->ExtentTable[0].cl_offset) {
		/* No cut or divide action were done. Set the Blade fileds */
		FileOffsetSet(pextent_file,0,0);
	} else {
		/* Search for the extent number, that in it is was done the latest cut or divide */
		for(i=1; i<=(int)pextent_window->ExtentLast; i++) {
			if(pextent_window->ExtentTable[i].cl_offset > pextent_window->ExtentTable[0].cl_offset) {
				break;
			}
		}
		/* Set the Blade fileds */
		FileOffsetSet(pextent_file, pextent_window->ExtentTable[0].cl_offset, (i-1));
	}
	return XTVFS_SUCCEED;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS SearchLinkedFiles4Window (int ExtFileMemHandle, unsigned long table_number, 
					EXTENT_WINDOW **pwindow, EXTENT_FILE **plinkedFile)
/*!<
  \Description: Search for a specified window (a specified table number) within the linked files.
    \Parameters: 
    \- ExtFileMemHandle : in, Extent file memory handle (index to entry in the Extent files pool.
	\- table_number     : in, Reuqired table number.
	\- pwindow          : out,Pointer to found extent window (0 if not found).
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SearchLinkedFiles4Window) /* automatically added */ 
	EXTENT_FILE   *pextent_file;
	EXTENT_WINDOW *plinked_window; 
	int           next_linked, i;
	int           found=0;
	XTVFSSTATUS   ret = XTVFS_SUCCEED;

	*pwindow=0;
	pextent_file = GetExtentFile(ExtFileMemHandle);
    i=1;
	next_linked = pextent_file->LinkedNumber;
	/* If no linked files, just exit */
	if (!next_linked) {
		return (ret);
	}
	/* There are linked files. Search the required window */
	plinked_window = GetExtentFile(pextent_file->LinkedNumber)->pExtentWindow;
    /* Check arguments */
	if (table_number >= plinked_window->TablesCount){
		XDEBUG_ERROR_1(0u,"OB@NDS !!!!! GetExtentWindowFromDisk : wrong required extent table number : %lu", table_number);
		return (XTVFS_E_ARGUMENT);
	}
	while ((next_linked!= ExtFileMemHandle) && (i<=MAX_LINKED)){
		*pwindow = GetExtentFile(next_linked)->pExtentWindow;
		if ((*pwindow)->TableNumber == table_number) {
			found = 1;
			*plinkedFile = GetExtentFile(next_linked);
			break;
		}
		else {
			i++;
			next_linked = GetExtentFile(next_linked)->LinkedNumber;
		}
	}
	if ( (next_linked!= ExtFileMemHandle) && (!found) ) {
		XDEBUG_ERROR_1(0u,"OB@NDS : SearchLinkedFiles4Window : Linkes are not closed loop, file %d !!!!!",ExtFileMemHandle);
		*pwindow = 0;
		return (XTVFS_ERROR);
	}
    if (!found) {
		*pwindow = 0;
    }
	return (ret);
}
/*-------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-\
    / 4. Extent Manager Internal functions
\-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*-------------------------------------------------------------*/
/* Internal functions for Extent file open and close functions */
/*-------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
void BuildExtFileMode (enum FileOpenFlag openFlag,word *flag, word *mode)
/*!<
  \Description: Build the extent file mode & flag out of the Stream file mode
  \Parameters:
      \- openFlag : in,  Stream file mode (RegularWrite, ReadOnly,Append, Truncate, Looping etc)
      \- flag     : out, Extent file flag
	  \- mode     : out  Extent file mode
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    /* If Read only */
	if (openFlag == WFOF_ReadOnly) {
		*flag = PO_RDONLY;
		*mode = PS_IREAD;
		return;
	}
	/* Not Read-Only. Extent file mode : by default it is Create & Read\Write */
	*flag = PO_RDWR;
	/* Check the additional flags (derived from the mode of the Stream file) */
	/* All stream files are looping  */
		*flag += PO_LOOP;
    /* Build the Extent file mode */   
	*mode = PS_IREAD;
	if(!(*flag & PO_RDONLY)) {
		*mode |= PS_IWRITE;
	}
	return;
}
/*---------------------------------------------------------------------------*/
XTVFSSTATUS FindLinkedFiles(char* fileName, int ExtFileMemHandle, word flag, EXTENT_FILE* pextent_file)
/*!<
  \Description: Before allocating a new Extent Window from the Extent windows pool, check that 
                 there isn't already an opened instance of the same extent file, and if so, 
				 check if we cant reuse the same Extent window. 
			 1. Try to find the same Extent file in the Extent files pool. 
			    If found, build the links :
		        current->found->current (2 files linked)
				current -> found1 -> found2 -> current  (3 files linked)
				current -> found1 -> found2 -> found3 -> current (4 files linked) 
				and so on.
			 2. Link the first found window to the new file (just for now).
			 3. Check Looping :
			    If one of the linked files is Looping, it means a Blade was already allocated, 
			 	so needs to :
					a. Link the Blade also to the new file. 
					b. Set the Looping flag of the new file (just for be sure, because we use a shared
					   window for now, and the indication should have been set).
				If the new file is Looping, it means that a Blade must be allocated, so :
				   a. Allocate a new Blade.
				   b. Link it to ALL the linked files.
				   c. Set the Looping flag of ALL the linked files.
			 4. Return pointer to the first linked file's window (use this window for now). 

  \Parameters:
	\- fileName         : in, The current Stream file name.
	\- ExtFileMemHandle : in, handle (index) of the current file entry in the extent files pool 
	                      in the Extent files pool. 
	\- flag             : in, The current Extent file open flag 
	\- pextent_file     : in, Pointer of the current file entry in the Extent files pool
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FindLinkedFiles) /* automatically added */ 
	EXTENT_WINDOW	*pwindow = 0;
	int				blooping = !!(flag & PO_LOOP);
	int             linked_blooping = 0;
	int				first_linked, next_linked = 0;
	int             i=1;                          /* Number of linked files (1..MAX_LINKED) */
	int             linked_num[(MAX_LINKED+1)+1];     /* Index of linked files in extent files pool */
    XTVFSSTATUS     stat = XTVFS_SUCCEED;

	ARGSUSED_PVOID((PFVOID) fileName) ; 
	/* Reset the linked_num array */
	memset (linked_num, 0, sizeof(linked_num));
    /* Try to find the biggest index of linked file in the extent files pool */
	stat = FindMaxAlreadyOpenedFile(ExtFileMemHandle, &linked_num[i]);
	if(XTVFS_SUCCEED != stat){
		XDEBUG_ERROR_1(0u,"XTVFS::FindLinkedFiles : FindMaxAlreadyOpenedFile failed (ExtFileMemHandle = %d) !!!!!",	ExtFileMemHandle); 
		return stat;
	}

    /* Was at least one link found ? */
    if (linked_num[i] <= 0 ){
		/* No, no linked files found */
#ifdef XTVFS_FULL_DEBUG
		XDBG_Printf("\nOB@NDS FindLinkedFiles : To the new extent file (Mem handle = %d) not found linked files\n",
			ExtFileMemHandle); 
#endif /* DEBUG */
		return (XTVFS_SUCCEED);
	}
	/* Yes, at least one link was found */
	/* Map the whole links */
	first_linked = linked_num[i];
	linked_blooping = ExtentWindowIsLooping(GetExtentFile(first_linked)->pExtentWindow);
	next_linked = GetExtentFile(first_linked)->LinkedNumber;
    while ( next_linked && (next_linked !=first_linked ) && (i<=MAX_LINKED) ){
	   /* Get the Looping indication of the linked files for later use */
	   linked_blooping = linked_blooping || ExtentWindowIsLooping(GetExtentFile(linked_num[i])->pExtentWindow);
	   i++;
	   linked_num[i] = next_linked;
	   next_linked = GetExtentFile(next_linked)->LinkedNumber;
   }
	/* If number of linked files > MAX_LINKED, exit with error */
	if (i > MAX_LINKED){
		XDEBUG_ERROR_2(0u,"OB@NDS !!!!! FindLinkedFiles:Too much Linked Files : %d (Allowed %d) ", i, MAX_LINKED);
		return XTVFS_ERROR;
	}
    /* Build the linkes */
    /* 1. Link to new file to the first linked file found */
	GetExtentFile(ExtFileMemHandle)->LinkedNumber = linked_num[1];
	/* 2. Link the last linked file found in the linked chain to the new file */
	GetExtentFile(linked_num[i])->LinkedNumber = ExtFileMemHandle;
#ifdef XTVFS_FULL_DEBUG
	/* Print the whole links */
	/* Use link_num[1] as a temp variable */
	linked_num[1] = ExtFileMemHandle;
	XDBG_Printf("\nOB@NDS FindLinkedFiles : To the new extent file (Mem handle = %d) found the following %d number of linked files : \n", ExtFileMemHandle, i );
	i = 1;
	while ( (GetExtentFile(linked_num[1])->LinkedNumber != ExtFileMemHandle) && (i<=MAX_LINKED) ){
		XDBG_Printf("\nOB@NDS FindLinkedFiles : %d extent file Mem handle %d ", i, GetExtentFile(linked_num[1])->LinkedNumber);
		i++;
		linked_num[1] = GetExtentFile(linked_num[1])->LinkedNumber;
	}
	XDBG_Printf("\nSZ@NDS : FindLinkedFiles:Use linked file %d\n", pextent_file->LinkedNumber);
#endif /* DEBUG */
  
   	/* Check if new extnet file is Looping or the linked files indication is Looping : 	
	   1. If linked files are Looping => the new extent file is Looping too :
	       a. Link the Blade to the new extent file memory handle.
	   2. If the new file is Looping (and the linked files not), all the files should be Looping :
	       a. Allocate a new Blade.
		   b. Link it to ALL the linked and the new extent file memory handles.
		   c. Set the Looping flag to ALL the linked and new extent file memory handles. 
	   For now, we assume that the extent window of the first linked file is good to use. */
	pwindow = GetExtentFile(pextent_file->LinkedNumber)->pExtentWindow;
	pextent_file->pExtentWindow = pwindow;
	/* Are the linked files Looping ? */
	if(linked_blooping){
		/* Yes, just link the Blade to the new extent file */
		pextent_file->pCuttingEdge = GetExtentFile(pextent_file->LinkedNumber)->pCuttingEdge;
		if (!pextent_file->pCuttingEdge) {
			XDEBUG_ERROR_1(0u,"OB@NDS !!!!! FindLinkedFiles : Blade should be, be it isn't, file %d !!!!", ExtFileMemHandle);
			return XTVFS_ERROR; 
		}
		/* Make sure the Looping indication is set */
		ExtentWindowSetLooping(pwindow);
	} else {
			/* Every stream file is Looping */
			/* Needs to allocate a new Blade */
			if  (!pextent_file->pCuttingEdge) {
				BLADE* pblade = AllocateBlade();
				if(!pblade) {
					XDEBUG_ERROR_1(0u,"SZ@NDS : FindLinkedFiles:AllocateBlade failed, file %d !!!!!",ExtFileMemHandle);
					return XTVFS_ERROR;
				}
				/* Link the Blade to the new extent file */
				pextent_file->pCuttingEdge = pblade;
			}
			/* Set the current window to Looping */
			ExtentWindowSetLooping(pwindow);
		}
	/* If the linked files are Looping or the new file is Looping, pass through all the linked
	   files to make sure all the Looping indication and all the links to Blade are correct. 
	   Note that if the new file is Looping, we need to update all the linked files, so we don't
	   print errors */
	if (linked_blooping || blooping) {
		linked_num[1] = GetExtentFile(ExtFileMemHandle)->LinkedNumber;
		i = 1;
		while ( (linked_num[1]!= ExtFileMemHandle) && (i<=MAX_LINKED) ){
			/* Check that all windows have the Looping flag on */
			if (!ExtentWindowIsLooping(GetExtentFile(linked_num[1])->pExtentWindow)){
				if (linked_blooping) {
					XDEBUG_ERROR_1(0u,"OB@NDS : FindLinkedFiles: Not all files Looping !!!!! (missing in file %d)", linked_num[1]);
				}
				ExtentWindowSetLooping(GetExtentFile(linked_num[1])->pExtentWindow);
			}
			/* Check that all files have link to the same Blade */
			if (GetExtentFile(linked_num[1])->pCuttingEdge != GetExtentFile(ExtFileMemHandle)->pCuttingEdge) {
				if (linked_blooping) {
					XDEBUG_ERROR_1(0u,"OB@NDS : FindLinkedFiles: Not all files linked to the same Blade !!!!! (Problem in file %d)", linked_num[1]);
				}
				GetExtentFile(linked_num[1])->pCuttingEdge = GetExtentFile(ExtFileMemHandle)->pCuttingEdge; 
			}
			i++;
			linked_num[1] = GetExtentFile(linked_num[1])->LinkedNumber;
		}
	}

	/* Return the found extent window index */
	return (XTVFS_SUCCEED); 
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS SetExtentForTruncate (int ExtFileMemHandle)
/*!<
  \Description: Before this function the extent file has been deleted from the desk (and re-opened), 
                so no extent tables. (Note that also there are no linked files).
				Sets the extent file and window after extent file truncate :
				 1. Allocate new extent window to the file.
				 2. Init the extent management parameters. 
				 3. If Looping set the Looping flag and allocate Blade.
				 4. Set window is initialized.
  \Parameters:
      \- ExtFileMemHandle : in, Extent file memory handle (index to extent files pool)
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SetExtentForTruncate) /* automatically added */ 
    EXTENT_FILE    *pextent_file;
	EXTENT_WINDOW  *pextent_window;
	int            ExtWinMemHandle;
	xtvfsFile      phandle;
	XI64           offset;

	/* Check functions arguments */
	if (WrongExtFileMemHandle(ExtFileMemHandle)) {
		assert (!WrongExtFileMemHandle(ExtFileMemHandle));
		return XTVFS_ERROR;
	}
    /* Get pointer to extent file */
	pextent_file = GetExtentFile (ExtFileMemHandle);
	/* Allocate new extent window */
	if ((!pextent_file->pExtentWindow) || ((EXTENT_WINDOW*)ENTRY_ALLOCATED==pextent_file->pExtentWindow)) {
		ExtWinMemHandle = GetFreeWindow();
		if (!ExtWinMemHandle){
			XDEBUG_ERROR_0(0u,"OB@NDS !!!!! SetExtentForTruncate : out of extent window resource !!!!!");
			return (XTVFS_E_MFILE);
		}
		pextent_window = GetExtentWindowFromPool (ExtWinMemHandle);
		/* Linked the new window to the extent file */
		pextent_file->pExtentWindow = pextent_window;
	}
	else {
		XDEBUG_WARNING_1(0u,"OB@NDS : SetExtentForTruncate : there should not be a window, but there is one, file %d !!!",
			ExtFileMemHandle);
		pextent_window = pextent_file->pExtentWindow;
	}
	/* Mark the window as not initialized */
	ExtentWindowSetNotInitialised(pextent_window);
	/* Set zero size to file */
	phandle = pextent_file->Handle;
	XI64SetLong (&offset,0,0);
	po_chsize(phandle, &offset);
	/* Set window parameters */
	pextent_window->TablesCount = 1;
	FileSizeSet(pextent_window, 0);
	ExtentLastSet(pextent_window, 0);
	/* Reset first extent element */
	pextent_window->ExtentTable[0].cl_offset = 0;
	pextent_window->ExtentTable[0].cl_start = 0;
	/* Every stream file is Looping  */
		/* Set Looping indication to window */
		ExtentWindowSetLooping(pextent_window);
		/* Check if Blade is already allocated (not supposed to be allocated) */
		if (!pextent_file->pCuttingEdge) {
			/* Not allocated. Allocate Blade */
			BLADE* pblade = AllocateBlade();
			if(!pblade) {
				XDEBUG_ERROR_0(0u,"OB@NDS !!!!! SetExtentForTruncate : AllocateBlade failed !!!!!");
				FreeExtentWindow(pextent_window);
				pextent_file->pExtentWindow = (EXTENT_WINDOW *)ENTRY_ALLOCATED;
				return (XTVFS_E_MFILE);
			}
			/* Link the Blade to the new extent file */
			pextent_file->pCuttingEdge = pblade;
		}
		FileOffsetSet(pextent_file, 0, 0);
	ExtentWindowSetInitialised(pextent_window);
	return (XTVFS_SUCCEED);
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS ExtOpenMode(int extFileMemHandle, enum FileOpenFlag openFlag, int context)								
/*!<
  \Description: Deal with all the open modes possibilities : 
	Append	  : Needs the last extent window.
	Read-Only and Regular-Write: can use any window.
	Truncate  : The file has just been deleted (no linked files), and no tables. Just need to 
				 init the extent management parameters. 

  \Parameters: 
      \- extFileMemHandle : 
      \- openFlag : 
      \- context : 
  \Returns: XTVFSSTATUS

	Note : New extent window didn't allocated yet. If linked files found, we currently used
		   one of the linked files' window (shared window).
		   In the following, if the called function will allocate a window, and an error will 
		   occur, the function must free the window before exit with error 
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS 	status = XTVFS_ERROR;
	int 			table_number = 0;
	EXTENT_FILE*	pext_file;
	XDEBUG_DEFINE_FUNC(ExtOpenMode); 
	
	pext_file = GetExtentFile(extFileMemHandle);
	pext_file->bWrite = 1;
	if(openFlag == WFOF_Truncate){		
		status = SetExtentForTruncate (extFileMemHandle);
	} else {
		table_number = EXTENT_ANY_TABLE;
		if(openFlag == WFOF_ReadOnly){
			pext_file->bWrite = 0;
		} else if(openFlag == WFOF_Append){
			table_number = EXTENT_LAST_TABLE;
		}
        /* else, openFlag == WFOF_RegularWrite or WFOF_Looping */
		status = ExtentGetTable (extFileMemHandle, table_number, context);
	}
	if (status != XTVFS_SUCCEED) {
		XDEBUG_ERROR_2(0u,"Failed. openFlag=%d. table_number=%d",openFlag, table_number);
	}

	return status;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS SetExtentForLooping (int ExtFileMemHandle, int context)
/*!<
  \Description: Sets the extent file and window for extent file opened in Looping :
				 1. Get Extent table number 0.
				 2. If Looping indication not exist or no Bldae pointer :
				     a. If no linked files, try to allocate Blade and set its values now.
					    (This situation can occur when opening a non-existing file (no data in the
						file) or when no cut/divide actions were taken, because in this cases
						in other opening modes there is no need in Blade).
					 b. If linked files exists, there is an error, because the Blade should have 
					     been allocated before (in FindLinkedFiles).
  \Parameters:
      \- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool)
	  \- context          : in,  Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SetExtentForLooping) /* automatically added */ 
	EXTENT_FILE *pextent_file;
	XTVFSSTATUS ret;

    /* Check functions arguments */
 	if(WrongExtFileMemHandle(ExtFileMemHandle)) {
		assert(!WrongExtFileMemHandle(ExtFileMemHandle));
		return XTVFS_ERROR;
	}
    /* Get table 0 for Looping */
	ret = ExtentGetTable (ExtFileMemHandle,0,context);
	if (XTVFS_SUCCEED != ret){
#ifdef DEBUG
		XDEBUG_ERROR_2(0u,"OB@NDS : SetExtentForLooping : Failed to get table 0, file %d, error code %d !!!!!",
			ExtFileMemHandle,ret);
#endif
		return ret;
	}
	pextent_file = GetExtentFile (ExtFileMemHandle);
	/* Is there no Looping indication or no link to Blade ? */
	if ( (!ExtentWindowIsLooping(pextent_file->pExtentWindow)) || (!pextent_file->pCuttingEdge) ){
		ret = SetBladeFromTable(ExtFileMemHandle);
		if (XTVFS_SUCCEED != ret) {
			XDEBUG_ERROR_2(0u,"OB@NDS : SetExtentForLooping : Failed to allocate Blade, file %d, error code %d !!!!!", ExtFileMemHandle,ret);
		}
	}
	return ret;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS ExtentBreakLinksTo (int ExtFileMemHandle)
/*!<
  \Description: Break linkes to the specified extent file.
  \Parameters:
	\- ExtFileMemHandle : in, Extent file memory handle (index to entry in extent files pool)
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ExtentBreakLinksTo) /* automatically added */ 
	int          i=0;                          
	int linked_num[MAX_LINKED+1];     /* Table of all linked files and current file */
	EXTENT_FILE* pextent_file;

	/* Check functions arguments */
 	if(WrongExtFileMemHandle(ExtFileMemHandle)) {
		assert(!WrongExtFileMemHandle(ExtFileMemHandle));
		return XTVFS_ERROR;
	}
	/* Reset the linked_num array */
	memset (linked_num, 0, sizeof (linked_num));
    /* Get pointer to extent file entry */
	pextent_file = GetExtentFile (ExtFileMemHandle);
	/* Get the firsr linked file (if exists) */
	linked_num[i] = pextent_file->LinkedNumber;
   	/* Are there any links ? */
	if (!linked_num[i]) {
		/* No, exit */
		return XTVFS_SUCCEED;
	}
	/* There are links, get all the links */
	while ( (linked_num[i] != ExtFileMemHandle) && (i<MAX_LINKED) ) { 
		i++;
		linked_num[i] = (GetExtentFile(linked_num[i-1]))->LinkedNumber;
	}
    if (linked_num[i] != ExtFileMemHandle) {
		XDEBUG_ERROR_1(0u,"OB@NDS : ExtentBreakLinksTo : Linkes are not closed loop, file %d !!!!!",ExtFileMemHandle);
		return (XTVFS_ERROR);
	}
	/* Decrement the last linked (which is the file we want to exclude */
	i--;
	/* If only 2 files were linked, need to cancel the link */
    if (i==0) {
		GetExtentFile(linked_num[i])->LinkedNumber = 0;
    }
	else if (i > 0) {  /* i should never be -1,but check anyway, fixes Klocwork warning */
		/* More than 2 files linked. Build a new links without the specified file.
		   Need that the last found linked file will be linked to the first found linked file */
		GetExtentFile(linked_num[i])->LinkedNumber = linked_num[0];
	} else { /* i is negative */
		XDEBUG_ERROR_0(0u, "First extent file in linked list points to itself!");
		pextent_file->LinkedNumber = 0;
		return (XTVFS_ERROR);
	}
	/* Unlink the specified file */
	pextent_file->LinkedNumber = 0;

	return XTVFS_SUCCEED;
}

/*-------------------------------------------------------------*/
/* Internal functions for Extent Set Size function             */
/*-------------------------------------------------------------*/

#if defined(FREE_SPACE) && !defined(LOW_FREE_SPACE)
/*============================================================================*/
static XTVFSSTATUS GetPpartNumberFromExtMemHandle(int ExtFileMemHandle,int *ppartno)
/*!<
  \Description: Returns the physical partition number corresponding to the given extent memory handle
  \Parameters:  
     \- ExtFileMemHandle  : in, extent memory handle.
     \- ppartno           : out, physical partition number
  \Returns: XTVFS_SUCCEED, or XTVFS_ERROR if failed.

\*============================================================================*/
{
	XDEBUG_DEFINE_FUNC(GetPpartNumberFromExtMemHandle) /* automatically added */ 
	XTVFSSTATUS ret = XTVFS_SUCCEED;

    /* Get pointer to extent file entry in the extent files pool */
	EXTENT_FILE* pextent_file = 0;
	pextent_file = GetExtentFile(ExtFileMemHandle);
	if(!pextent_file){
		XDEBUG_ERROR_1(0u,"XTVFS::GetPpartNumberFromExtMemHandle pextent_file = 0, ExtFileMemHandle = %d !!!!!,ExtFileMemHandle ");
		assert (pextent_file);
		return XTVFS_ERROR;
	}
	/* Get the ppartno from file handle.Also checks range validity*/
	ret = GetPpartNumberFromFileHandle(pextent_file->Handle,ppartno);
    if(XTVFS_SUCCEED != ret){
		XDEBUG_ERROR_1(0u,"XTVFS::GetPpartNumberFromExtMemHandle : GetPpartNumberFromFileHandle failed,handle = %d !!!!!",pextent_file->Handle);
		return XTVFS_ERROR;
	}
    return XTVFS_SUCCEED;
}
#endif
/*============================================================================*/
XTVFSSTATUS GetPpartNumberFromFileHandle(int handle,int *ppartno)
/*!<
  \Description: Returns the physical partition number corresponding to the given extent memory handle
  \Parameters:  
     \- handle  : in,  extent file handle.
     \- ppartno : out, physical partition number
  \Returns: XTVFS_SUCCEED, or XTVFS_ERROR if failed.

\*============================================================================*/
{
	XDEBUG_DEFINE_FUNC(GetPpartNumberFromFileHandle) /* automatically added */ 
    PC_FILE      *pfile = 0;

    /*Get file descriptor*/
    pfile = pc_fd2file(handle,0);
	if(!pfile){
		XDEBUG_ERROR_1(0u,"XTVFS::GetPpartNumberFromFileHandle pc_file = 0,handle = %d !!!!!",handle);
		assert (pfile);
		return XTVFS_ERROR;
	}

	/*Get physical partition number*/
    *ppartno = LPART_TO_PPART_NUMBER(pfile->pobj->plpart);
	/*Check the ppartno - to be on the safe side*/
	if(!IS_OPEN_PPART(*ppartno)){
		*ppartno = -1;
		return XTVFS_ERROR;
	}
    return XTVFS_SUCCEED;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS IsOnSamePpartByName(int ppartno,int ext_mem_handle, char *file_name,int *is_same)
/*!<
  \Description: Checks if the name of the file represented by ex_mem_handle is the
                same as given file name and that both files reside on the same physical partition.
  \Parameters:  
  \- ext_mem_handle :  in , Extent memory handle of first file.
  \- file_name      :  in , File name of second file
  \- is_same        :  out, TRUE if on the same ppart,FALSE otherwise
    \Returns:   XTVFS_SUCCEED or error value if happened.
  \*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(IsOnSamePpartByName) /* automatically added */ 
	PC_FILE		*pfile = 0;
    EXTENT_FILE *pextent_file = 0;
	
	*is_same = FALSE;

	pextent_file = GetExtentFile(ext_mem_handle);
	if(!pextent_file){
		XDEBUG_ERROR_1(0u,"XTVFS::IsOnSamePpartByName. GetExtentFile returned 0. Probably extent memory handle  is wrong. ext_mem_handle = %d!!!!!", ext_mem_handle);
		return XTVFS_ERROR;
	}
	/*If it's unused entry, we have nothing to look in*/
	if(0 == pextent_file->pExtentWindow){
		return XTVFS_SUCCEED;
	}

	/*If it's the same name*/
	if(!strcmp(pextent_file->Name, file_name)){
		pfile = pc_fd2file(pextent_file->Handle,0);
		if(!pfile){
			XDEBUG_ERROR_1(0u,"XTVFS::IsOnSamePpartByName. pc_fd2file returned 0. Probably file handle is wrong. handle = %d!!!!!", pextent_file->Handle);
			return XTVFS_ERROR;
		}
		*is_same = (pfile->pobj->plpart->phpart->ppart_number == ppartno);
		
	}
	return XTVFS_SUCCEED;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS FindMaxAlreadyOpenedFile(int ExtFileMemHandle, int *max_opened_extent_handle)
/*!<
  \Description: Try to find the greatest index in extent memory file pool which represent an opened
                extent file which is the same as represented by ExtFileMemHandle.
				This is done in order to link theses extent handles
	
  \Parameters:  
  \- ExtFileMemHandle               :  in  , Extent memory handle of extent file.
  \- max_opened_extent_handle :  out , Extent memory handle opened to the same as ExtFileMemHandle.
    \Returns:   XTVFS_SUCCEED or error value if happened.
  \*---------------------------------------------------------------------------*/

{
	PC_FILE *pfile;
	PC_FILE *pfile_orig;
	PCFD    i;
	PCFD    extent_file_index;
    PCFD    origin_file_index;

	/*First,set return value as not found*/
	*max_opened_extent_handle = 0;

	/*Get the entry number of the extent file in PC_FILE pool*/
	origin_file_index = GetExtentFile(ExtFileMemHandle)->Handle;
	pfile_orig = pc_fd2file(origin_file_index,0);
	if(!pfile_orig) {
		return XTVFS_ERROR;
	}

    for(i = MAX_EXT_FILE_MEM_HANDLE; i >= MIN_EXT_FILE_MEM_HANDLE; i--) {

		/*Ignore unused entries*/
		if(0 == GetExtentFile(i)->pExtentWindow) {
			continue;
		}
		/*Ignore entries which are in the middle of allocation process*/
		if((EXTENT_WINDOW*)ENTRY_ALLOCATED == GetExtentFile(i)->pExtentWindow) {
			continue;
		}

		/*Ignore the PC_FILE of the extent we look its links*/
		if(i == ExtFileMemHandle) {
			continue;
		}
		extent_file_index = GetExtentFile(i)->Handle;
		if (TRUE == pc_fd_is_zombie(extent_file_index)) {
			continue ; 
		}
		/*Get the PC_FILE of the extent file*/
		pfile = pc_fd2file(extent_file_index,0);
		if(!pfile) {
			return XTVFS_ERROR;
		}
		/*If the same extent file is already opened*/
		if(pfile->pobj->finode == pfile_orig->pobj->finode ){
			*max_opened_extent_handle = i;
			break;
		}
	}
	return XTVFS_SUCCEED;
}

 
char * GetExtentPool(void) 
{
	char *pExtentPool = NULL;

	XDEBUG_DEFINE_FUNC(GetExtentPool); 
	

	XDEBUG_LOW_REPORT_1(0u, "ENTER: s_ExtentPoolMemState=%d",s_ExtentPoolMemState); 
	XDEBUG_ASSERT(EXTENT_POOL_MEM_STATE_UNUSED == s_ExtentPoolMemState); 
	XERR_GO(EXTENT_POOL_MEM_STATE_UNUSED == s_ExtentPoolMemState); 
	s_ExtentPoolMemState = EXTENT_POOL_MEM_STATE_HIJACKED ; 
	
	pExtentPool = s_ExtentPoolMem;
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u, "EXIT:pExtentPool=%p",pExtentPool); 
	return pExtentPool ; 
}

unsigned long GetExtentPoolSize(void)
{
	return sizeof(s_ExtentPoolMem); 
}

void ReleaseExtentPool(void)
{
	XDEBUG_DEFINE_FUNC(ReleaseExtentPool); 
	XDEBUG_LOW_REPORT_0(0u, "ENTER:"); 
	XDEBUG_ASSERT(EXTENT_POOL_MEM_STATE_HIJACKED == s_ExtentPoolMemState); 
	memset(s_ExtentPoolMem, 0 , sizeof(s_ExtentPoolMem)); 
	s_ExtentPoolMemState = EXTENT_POOL_MEM_STATE_UNUSED ; 
	XDEBUG_LOW_REPORT_0(0u, "EXIT:"); 
}

void ResetExtentPoolState(void)
{
	XDEBUG_DEFINE_FUNC(ResetExtentPoolState); 
	XDEBUG_LOW_REPORT_0(0u, "ENTER:"); 
	s_ExtentPoolMemState = EXTENT_POOL_MEM_STATE_UNUSED ; 
	XDEBUG_LOW_REPORT_0(0u, "EXIT:"); 
}

#define MAX_CLUSTERS2TRY 6 /* max. number of clusters, which could be truncated */
XTVFSSTATUS ExtentSetLastCluster(int extHandle, CLUSTERTYPE clno)
{
	EXTENT_FILE* 	pextent_file;	
	CLUSTERTYPE	 	extent_size, next_extent_offset, 
		             last_extent = UNDEFINED_UL, old_last_extent, new_max_offset = UNDEFINED_UL, 
		             old_max_offset, data_cluster_size,
		             end_cluster;	// last file cluster + 1
	EXTENT_WINDOW	*pextent_window;
	XULONG			extent_number = 0; 
	int				table_number, b_found = 0, sectors2try;
	EXTENT			*pextent = 0, *pnext_extent;	
	PC_FILE*		pextent_pc_file;
	XI64			extent_file_size;
	int				ppartno = -1;   /* to discover non-initialized */ 
	LPARTITION		*plpart ; 
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(ExtentSetLastCluster) ;
		
	XDEBUG_LOW_REPORT_2(0u, "Enter:extHandle=%d, clno=%lu", extHandle, clno); 
	pextent_file = GetExtentFile(extHandle);
	GetPpartNumberFromFileHandle(pextent_file->Handle, &ppartno); 
	plpart = pc_prtno2prt(ppartno, STREAM_PARTITION,FALSE); 
	old_max_offset = 0 ;/*in order to avoid warning*/
	pextent_window = pextent_file->pExtentWindow ; /*This is done in order to avoid warning, and avoid accessing a NULL pointer
													in the print, in the end of the function.*/
	old_last_extent = pextent_file->pExtentWindow->ExtentLast;
	sectors2try = MAX_CLUSTERS2TRY * plpart->secpalloc;
	/* find table and extent , containing clno - We will always go into this function, as the file size is not zero. */
	for(table_number =  (int)pextent_file->pExtentWindow->TableNumber; 
		(!b_found) && (table_number >= 0) && (sectors2try > 0); table_number--)
	{
		status = ExtentGetTable (extHandle, table_number, -1);
		XERR_GO(status == XTVFS_SUCCEED);
		pextent_window = pextent_file->pExtentWindow;
		last_extent = pextent_window->ExtentLast;
		pextent = &pextent_window->ExtentTable[last_extent];
		old_max_offset = pextent->cl_offset;
		/* find the extent, containing clno */
		extent_number = last_extent;	
		do{
			next_extent_offset = pextent->cl_offset;
			pextent = &pextent_window->ExtentTable[--extent_number];
			extent_size = next_extent_offset - pextent->cl_offset;
			b_found = (pextent->cl_start <= clno) && 		
				(clno < (pextent->cl_start) + extent_size); 
			sectors2try -= (int)extent_size;
		}while( (extent_number > 0) && ( !b_found ) && (sectors2try > 0));
	}
	XERR_GO( b_found );
	table_number++;  /* it was decresed 1 time more then needed */
	
	pnext_extent = pextent + 1;
	end_cluster = clno + 1;
	extent_size 			= end_cluster - pextent->cl_start;
	new_max_offset 			= pextent->cl_offset + extent_size;
	/* fix the table if it is needed */
	if(new_max_offset < old_max_offset){	
		pnext_extent->cl_start = end_cluster; 
		pnext_extent->cl_offset 	= new_max_offset;
		pextent_window->ExtentLast 	= extent_number + 1;
		XDEBUG_ASSERT(pnext_extent == &pextent_window->ExtentTable[pextent_window->ExtentLast]);
		pextent_window->FileSizeCl = pnext_extent->cl_offset;
	}
	/* decrease extent file size if it is needed */
	last_extent = pextent_window->ExtentLast;
	if((table_number < (long)(pextent_window->TablesCount - 1)) || (old_last_extent != last_extent)){	
		pextent_pc_file = pc_fd2file(pextent_file->Handle, PO_WRONLY|PO_RDWR);
		data_cluster_size = pextent_pc_file->pobj->plpart->bytespcluster;		
		XI64SetLong(&extent_file_size, 0, (table_number * data_cluster_size) + ((last_extent + 1) * EXTENT_SIZE));
		po_chsize(pextent_file->Handle, &extent_file_size);
		pextent_window->TableNumber = table_number;
	}
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_6(0u, "Exit:status=0x%x extent_number=%lu, last_extent=%lu, FileSize=%lu new_max_offset=%lu, old_max_offset=%lu", 
		status, extent_number, last_extent, pextent_window->FileSizeCl, new_max_offset, old_max_offset); 
	if(status != XTVFS_SUCCEED){
		XDEBUG_ERROR_6(0u, "status=0x%x !!!!! extent_number=%lu, last_extent=%lu, FileSize=%lu new_max_offset=%lu, old_max_offset=%lu", 
			status, extent_number, last_extent, pextent_window->FileSizeCl, new_max_offset, old_max_offset); 
	}
	return status; 
}

/* This function acquire extent semaphore */
#define LOG_SECTOR_SIZE	(9)     /* 2^9 = 512 bytes per sector */
#define LOG_CLUSTER_IN_47SECTORS (6)	/* 2^6 =(3008 = cluster size/sector size)/47 */
CLUSTERTYPE Bytes2ClusterStreamOfset(const XI64* byteOffset)
{
	CLUSTERTYPE 	cluster_offset47;
	XI64 			xcluster_offset47;
	XLONG				high = 0;
	assert(((g_StreamAllocationUnit >> LOG_CLUSTER_IN_47SECTORS) << LOG_CLUSTER_IN_47SECTORS) == g_StreamAllocationUnit);
	XI64ShiftR(&xcluster_offset47, byteOffset, LOG_SECTOR_SIZE + LOG_CLUSTER_IN_47SECTORS);
	XI64GetLong(&xcluster_offset47, &high, &cluster_offset47);
	assert(high==0);
	return cluster_offset47/47;
}

void Cluster2BytesClusterStreamOfset(CLUSTERTYPE clusterOffset, XI64* byteOffset)
{
	XI64 			xcluster_offset47;
	XI64SetLong(&xcluster_offset47, 0, clusterOffset * 47);
	XI64ShiftL(byteOffset, &xcluster_offset47, LOG_SECTOR_SIZE + LOG_CLUSTER_IN_47SECTORS);
}


XTVFSSTATUS ExtentSetMinOffsetForEmptyFile(int extHandle, const XI64 *xminOffsetBytes)
	/*!<
	  \Description: 	Set min offset for empty file by changing the first extent offset 
	  				(the only existing extent), the blade and the window file size.
					The function acquire extent semaphore.
	  \Parameters:	
	  \- int : in, extent handle.
	  \- XI64* : in, min offset to set, in bytes.
	  \Returns: XTVFS_SUCCEED on success, XTVFS_ERROR if file is not empty. 
	  \*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status = XTVFS_ERROR;
	EXTENT_FILE	  		*pextent_file=0;	
	EXTENT_WINDOW		*pextent_window=0;
	CLUSTERTYPE			min_offset_cl=0;

	XDEBUG_DEFINE_FUNC(ExtentSetMinOffsetForEmptyFile) ;
	
	min_offset_cl = Bytes2ClusterStreamOfset(xminOffsetBytes);
	ExtIn();

	pextent_file = GetExtentFile(extHandle);
	pextent_window = pextent_file->pExtentWindow;

	if (pextent_window->ExtentLast != 0){
		/* We are not in emprty file*/
		XDEBUG_ERROR_2(0u, "The file is not empty. extHandle=%d, min_offset_cl=%lu", extHandle, min_offset_cl); 
		status = XTVFS_ERROR;
		XERR_GO(status==XTVFS_SUCCEED);
	}
	
	/* Set the last (which is also first) offset in the extent */
	pextent_window->ExtentTable[0].cl_offset = min_offset_cl;
	/* Set the absolute size */
	FileSizeSet(pextent_window, min_offset_cl);			
	/* Set the blade */ 		
	FileOffsetSet(pextent_file, min_offset_cl, 0);

	ExtOut();

	status = XTVFS_SUCCEED;	
	
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_2(0u, "Exit:extHandle=%d, status=0x%x",status, extHandle); 

	return status;

}


//check extent table consystency: cl_offset increases and cl_start > 0  
XTVFSSTATUS ExtentTableCheck(EXTENT_WINDOW	*pextent_window)
{
	XTVFSSTATUS 	status = XTVFS_ERROR;
	unsigned int 	i = 0, j = 1;
	EXTENT* 		extent_table = pextent_window->ExtentTable;
	unsigned char*	table = NULL;
	XDEBUG_DEFINE_FUNC(ExtentTableCheck);
	
    table = table; /* Avoide for compilation worning in release build */
	if(pextent_window->ExtentLast > 0){
		ASSERT_ERROR(extent_table[0].cl_start > 0);
		for(i = 1; i <= pextent_window->ExtentLast; i+=1){
			if(extent_table[i].cl_offset <= extent_table[i-1].cl_offset){
				ASSERT_ERROR(1 == i);	// only extent_table[0].cl_offset could be bigger than the next
			}
			ASSERT_ERROR(extent_table[i].cl_start > 0);
		}
	}
	status = XTVFS_SUCCEED;	
XDEBUG_EXIT_POINT	
	if(status != XTVFS_SUCCEED){
		XDEBUG_ERROR_2(0U," i = %u, ExtentLast =  %lu, Table: ", i, pextent_window->ExtentLast);
		for(j = 0; j <= pextent_window->ExtentLast; j++){
			XDEBUG_ERROR_3(0U," %d: %lu, %lu", j, 
							extent_table[j].cl_offset, extent_table[j].cl_start);
			table = (unsigned char*)&(extent_table[j]);
			XDEBUG_ERROR_8(0u,"Inconsistent Extent Table= %x %x %x %x : %x %x %x %x",
				table[0], table[1], table[2], table[3], table[4], table[5], table[6], table[7]);
		}
		
	}
	return status;
}

 
