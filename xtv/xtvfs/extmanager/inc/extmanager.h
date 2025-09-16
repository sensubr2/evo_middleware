/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Extent data types definition and extent internal functions.

  ===========================================================================
  VSS file:    $Workfile: ExtManager.h $    $Revision: 12 $
  VSS last change:    $Author: Szak $    $Date: 3/22/04 9:57 $    $Modtime: 3/19/04 10:22 $
  
\*****************************************************************************/

#ifndef H_EXTMANAGER
#define H_EXTMANAGER

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvfs_config.h"
#include "xsector.h"
#include "xtvdisk.h"
#include "extent.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_LINKED			STR_MAX_LINKED-1 /* Maximum number of ADDITIONAL linked files to the current file. 
                                                When an extent file is opened several times, we try 
                                               to use the same extent window. MUST BE < MAX_OPENED !!!!!!!    */

#define MAX_OPENED			(STR_MAX_OPENED + 1)  /* Maximum opened files allowed at a specific time 
													+ 1 for write to non-cluster based extent files or different endianess */
#define MAX_INDEX			MAX_OPENED
#define MAX_BLADES_COUNT	MAX_OPENED

#define MIN_EXT_FILE_MEM_HANDLE  (MAX_OPENED_FILES + 1)
#define MAX_EXT_FILE_MEM_HANDLE  (MAX_OPENED_FILES + MAX_OPENED)


typedef struct extent_t                       /* One Extent element definition */
{
	CLUSTERTYPE cl_offset;	            /* Offset in file in clusters (assuming all file 
	                                           blocks are contiguous ) */
	CLUSTERTYPE cl_start;	            /* the start cluster of extent */
}
EXTENT;

#define EXTENT_SIZE			sizeof(EXTENT)  /* Size of Extent element (in bytes) */

/* Number of Extent elements that enters in one Extent table */
#ifdef PC_DEBUG
#define	MAX_EXTENTS_COUNT	(512 / EXTENT_SIZE)
#else
#define	MAX_EXTENTS_COUNT	(EXT_TABLE_SIZE / EXTENT_SIZE)
#endif

#define	LAST_EXTENT_NUMBER	(MAX_EXTENTS_COUNT - 1)

/* Define Extent table : array of Extents elements */
typedef EXTENT				EXTENT_TABLE[MAX_EXTENTS_COUNT];
#define EXTENT_TABLE_SIZE	(sizeof(EXTENT_TABLE))

#define INITIALISED_FLAG	 1
#define LOOPING_FLAG		 2
#define WINDOW_UPDATED_FLAG  4

#define ENTRY_ALLOCATED     -1

/* Extent windows - structure to store Extent table from disk and extent managing data */
typedef struct extent_window            
{                                       
	EXTENT*			ExtentTable;
	unsigned long	ExtentLast;			/* Number of the last extent in the current table */
	CLUSTERTYPE		FileSizeCl;			/* Stream file size in clusters */
	unsigned long	TablesCount;		/* Number of extent tables for the related stream file.
	                                       0 - means free */
	unsigned long	TableNumber;		/* Number of this table. 
	                                       (-1) means Table was not initialised */
	unsigned long	Flags;				/* Looping, Busy flags */
}
EXTENT_WINDOW;

/* Blade - storing data related to Stream file cutting and dividing */
typedef struct                          
{
	CLUSTERTYPE		FileOffsetCl;			/* Start offset of bladed Stream file relative to the 
	                                       original file (in clusters)  */
	int				ExtentNumber;		/* Current cutting extent number. Always in the first table !!.
	                                       (-1) means blade is free */
}
BLADE;
#define FILE_NAME_SIZE 80
typedef struct extent_file
{
	EXTENT_WINDOW*		pExtentWindow;         /* Pointer to extent window structure, 0 - means free */
	int					Handle;				   /* Extent file handle */
	int					LinkedNumber;		   /* Number of linked files,0 means not linked */
	char				StreamFileFullName [FILE_NAME_SIZE];  /* Stream file path */
	char*				Name;  					/* pointer to beginning of file name in the path*/
	char				ExtentFileFullName[FILE_NAME_SIZE];  
	int					bWrite;				   /* 1 for write file */
	BLADE*				pCuttingEdge;		   /* Pointer to blade structure, 0 means file is not 
	                                              review buffer */
	EXTENT_FILE_BASE 	ExtentFileBase;											  	
	struct Lpartition	*pStreamLogicalPart;	/* The Stream Logical Partition */											  
}
EXTENT_FILE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
int				IsExtInitialized(void);
/*!<
  \Description: Returns Extent was Initialized indication.
  \Parameters:  None.
  \Returns: 1 if initialized, 0 if not.
\*===========================================================================*/
void            ExtIn(void);
/*!<
  \Description: Requests for the extent's semaphore.
  \Parameters:  None.
  \Returns: None.
\*===========================================================================*/
void            ExtOut(void);
/*!<
  \Description: Releases the extent's semaphore.
  \Parameters:  None.
  \Returns: None.
\*===========================================================================*/
XTVFSSTATUS     BuildExtFileName(const char* fileName, char* extFileName, int bpartitionBased);
/*!<
  \Description: Builds the Extent file name from the Stream file name (replace the file
                 extension from .str to .ext).
  \Parameters:  
	\- fileName    		: in,  Stream file name.
	\- extFileName 		: out, Extent file name.
	\- bpartitionBased	: in, 1, if file partition based, 0 - disc based
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*===========================================================================*/
EXTENT_FILE*	GetExtentFile(int ExtFileMemHandle);
/*!<
  \Description: Returns pointer to the entry matched to specified Extent file memory handle
                 in the extent files pool.
  \Parameters:  
	\- ExtFileMemHandle : in, Extent file memory handle (index to entry in extent files pool)
  \Returns: Pointer to the entry.
\*===========================================================================*/
void			ExtentLastSet(EXTENT_WINDOW *pwindow, unsigned long	extentLast);
/*!<
  \Description: Sets the ExtentLast field in the specified extent window.
  \Parameters:  
	\- pwindow    : in, Pointer to extent window in extent windows pool.
	\- extentLast : in, New value of ExtentLast.
  \Returns: None.
\*===========================================================================*/
void			ExtentWindowSetInitialised(EXTENT_WINDOW* pwindow);
/*!<
  \Description: Sets Window is initialized flag in the specified window.
  \Parameters:  
	\- pwindow    : in, Pointer to extent window in extent windows pool.
  \Returns: None.
\*===========================================================================*/
int             SameWindow(int ExtFileMemHandle);
/*!<
  \Description: Checks if the extent window of the specified extent file is also used by other
                 linked extent files. 
  \Parameters:  
	\- ExtFileMemHandle : in, Extent file memory handle (index to entry in extent files pool)
  \Returns: 0 if not shared, other if shared.
\*===========================================================================*/
XTVFSSTATUS		OpenNewWindow(EXTENT_FILE* pextent_file, EXTENT_WINDOW** pextent_window, int context);
/*!<
  \Description: Opens new window in a situation of linked files that share the specified file's
                 window. The function initialize the new window by copying the relevant fields
				 from the linked files' windows. 
  \Parameters:  
	\- pextent_file   : in,  Pointer to the extent file entry in the extent files pool.
	\- pextent_window : out, Pointer to pointer to the new extent window.
	\- context        :in,   Context handle.
  \Returns: XTVFS_SUCCED if ok, other if error.
\*===========================================================================*/
XTVFSSTATUS     UpdateLinkedTablesCount(int ExtFileMemHandle, unsigned long tablesCount);
/*!<
  \Description: Updates all linked files TablesCount field in the extent window (number of extent
                 tables available in the file).
  \Parameters:  
	\- ExtFileMemHandle : in, Extent file memory handle (index to entry in extent files pool)
	\- tablesCount      : in, New tablesCount value.
  \Returns: XTVFS_SUCCED if ok, other if error.
\*===========================================================================*/
void			FileSizeSet(EXTENT_WINDOW *pwindow, CLUSTERTYPE size);
/*!<
  \Description: Sets the file size filed in the extent window (size of file before any
                 cut or divide actions, in sectors).
  \Parameters:  
	\- pwindow    : in, Pointer to extent window in extent windows pool.
	\- size       : in, New file size value.
  \Returns: None.
\*===========================================================================*/
CLUSTERTYPE	FileSizeGet(EXTENT_WINDOW *pwindow);
/*!<
  \Description: Returns the file size filed from the extent window (size of file before any
                 cut or divide actions, in sectors).
  \Parameters:  
	\- pwindow    : in, Pointer to extent window in extent windows pool.
  \Returns: File size (in sectors) before any cut or divide actions.
\*===========================================================================*/
XTVFSSTATUS     ExtentAddWithoutLoc(unsigned int ExtFileMemHandle, CLUSTERTYPE clOffset,
								CLUSTERTYPE clStart, CLUSTERTYPE size, int context);
/*!<
  \Description: Add extent element to the extent table, without requesting for the extent semaphore.
  \Parameters:
	\- ExtFileMemHandle : in, Extent file memory handle (index to entry in extent files pool)
	\- lbaOffset        : in, Offset in the file, of the start of the extent (in sectors).
	\- lbaStart         : in, Lba on disk, of the start of the extent.
	\- size             : in, Size of the extent (in sectors).
	\- context          : in,  Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
/* historically extent tables are written to disk in big endian */
XTVFSSTATUS     ExtentTableRead(EXTENT_FILE *pextent_file, EXTENT*  pext, int count, int *preadActually);
/*!<
  \Description: Reads Extent Table from the Disk.
  \Parameters:
    \- pextent_file: in ,  Extent file 
	\- pbuf     : out,  Pointer to write the table in memory.
	\- count    : in ,  Number of bytes to write.
	\- preadActually: out,  	Number of bytes actually read.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
#ifdef ENABLE_LP64_SUPPORT 
XTVFSSTATUS     ExtentTableWrite(EXTENT_FILE *pextent_file,  long *buf, int count_to_write, int count_for_fsize, int *pwritten);
#else
XTVFSSTATUS     ExtentTableWrite(EXTENT_FILE *pextent_file,  dword *buf, int count_to_write, int count_for_fsize, int *pwritten);
#endif
/*!<
  \Description: Writes Extent Table to Disk.
  \Parameters:
    \- pextent_file       : in , Extent file
	\- buf      : in , Pointer to the start of the table in memory.
	\- count_to_write    : in , Number of bytes to write.
	\- count_for_fsize    : in , Number of bytes with real content to write. should be <= count_to_write.
	\- pwritten : out, Number of bytes actually written.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
XTVFSSTATUS ExtentUpdate(int ExtFileMemHandle, unsigned long CutTablesNumber);
/*!<
  \Description: Updates PC_FILE structures of cut and linked extent files.
				The function assumes that the file pointer of the specified file handle 
				(i.e., the fields fptr, fptr_cluster and fptr_block) are set to after the cut point .
  \Parameters:
	\- ExtFileMemHandle : in, Extent file memory handle (index to extent files pool)
	\- CutTablesNumber  : in, Number of cut tables
  \Returns: XTVFS_SUCCEED on success, other on error
\*===========================================================================*/

unsigned long ExtentCopyTables(int ExtFileMemHandle, unsigned long size, unsigned int	newExtFileMemHandle, 
									 int context);
/*!<
  \Description: Copies beginning of the current extent file to new extent file.
                Returnes number of the last copied sector.
				Updated Blade of original file, and element 0 of original file in the last 
				 current table (which will be the first table later).


  \Parameters:
	\- ExtFileMemHandle    : in,  Extent file memory handle (index to extent files pool)
	\- size                : in   Relative size to be divided (in sectors) (starting from current 
	                               beginning of the file)
    \- newExtFileMemHandle : in,  New Extent file memory handle (index to extent files pool)
	\- context             : in,  Context handle 
  \Returns: Number of last copied cluster (of Stream file).
\*---------------------------------------------------------------------------*/

XTVFSSTATUS    ExtentGetTable (int ExtFileMemHandle, int ExtentTableNumber, int context);
XTVFSSTATUS    ExtentGetWithoutLock(int ExtFileMemHandle, CLUSTERTYPE clOffset, CLUSTERTYPE* psize,
				 int* pcurrentExtent, CLUSTERTYPE *pcluster, CLUSTERTYPE *pNextCluster, int context);
CLUSTERTYPE    FileOffsetGet(EXTENT_FILE *pfile);
void           FileOffsetSet(EXTENT_FILE *pfile, CLUSTERTYPE offset, int extentNumber);
EXTENT_WINDOW* GetExtentWindowFromPool(int ExtWinMemHandle);
XTVFSSTATUS		ExtentWriteTableToDisk(int ExtFileMemHandle);
XTVFSSTATUS		UpdateLinkedTables(int ExtFileMemHandle, unsigned long firstDeletedTable, 
					unsigned long tablesCount, unsigned long totalTablesCount, CLUSTERTYPE fileSize );
void           FreeExtentWindow(EXTENT_WINDOW* pextent_window);
XTVFSSTATUS ExtentTableCheck(EXTENT_WINDOW	*pextent_window);

int ExtentFileOpenOnDisc(int ppartno, int ExtFileMemHandle, int context, FILE_OPEN_FLAG openFlag);
XTVFSSTATUS FindLinkedFiles(char* fileName, int ExtFileMemHandle, word flag, EXTENT_FILE* pextent_file);
void BuildExtFileMode (FILE_OPEN_FLAG openFlag, word *flag, word *mode);
void           FreeExtentFileResources (int ExtFileMemHandle);
XTVFSSTATUS GetMaxOffsetSecByExtHandle(int ExtFileMemHandle, unsigned long * pextentFileSize);
XTVFSSTATUS LinkedFilesSizeSet (EXTENT_FILE* pextent_file, unsigned long size);
XTVFSSTATUS ExtentFileCutTables(unsigned int ExtFileMemHandle, unsigned long CutTablesNumber);
CLUSTERTYPE Bytes2ClusterStreamOfset(const XI64* byteOffset);
void Cluster2BytesClusterStreamOfset(CLUSTERTYPE clusterOffset, XI64* byteOffset);
EXTENT_WINDOW* GetFreeExtentWindow(void);

XTVFSSTATUS FindBaseToOpenExtentFile(
		const char			*streamFileName,
		EXTENT_FILE_BASE 	extentBaseToSkip,
		word 				openFlag,
		word 				openMode,
		char 				*extentFileName,
		EXTENT_FILE_BASE	*pextentBase,
		xtvfsFile			*phandle,
		int 				context
		);

#endif  /* H_EXTMANAGER */







