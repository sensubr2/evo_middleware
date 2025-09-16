#include "xtvStubs.h"
/********************************************************************
 *	(C) NDS Technologies Israel, Ltd., 2000
 *	All rights reserved
 *
 *	Project:		XTV
 *	Module:			XTVFS
 *
 * (C)Copyright 2000 NDS Ltd - All Rights Reserved.
 *
 * Created by Avidan Lamdan, February 2000
 *
 * Version     |           comments           |  Date      |  Author
 * 1.0         | First release, will be fixed | 21/02/2000 |  AL
 *             | soon.                        |            |
 * 1.1		   | changed error values		  | 30/08/2000 |  SZ
 * 1.2         | Use XI64 ofsets and file	  | 12/11/2000 |  SZ
 *             | size to address >2GB files   |            |
  Last changed by $Author: Szak $
  $Modtime: 6/03/04 21:03 $
  $Revision: 68 $
  $History: XTVFSAPI.h $
 * 
 * *****************  Version 68  *****************
 * User: Szak         Date: 8/30/04    Time: 11:25
 * Updated in $/Tree/MODULES/Include
 * 
 * *****************  Version 66  *****************
 * User: Szak         Date: 4/13/04    Time: 16:03
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/include
 * 
 * *****************  Version 65  *****************
 * User: Obeneliy     Date: 13/04/04   Time: 9:55
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/include
 * 
 * *****************  Version 64  *****************
 * User: Obeneliy     Date: 1/04/04    Time: 11:03
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/include
 * Add new API XTVFS_DetailedDiskFreeSpace
 * 
 * *****************  Version 62  *****************
 * User: Dkharito     Date: 5/05/03    Time: 8:43p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/include
 * 
 * *****************  Version 5  *****************
 * User: Szak         Date: 4/01/03    Time: 12:03p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/XTVFS/Inc
 * 
 * *****************  Version 4  *****************
 * User: Szak         Date: 4/01/03    Time: 11:25a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/XTVFS/Inc
 * 
 * *****************  Version 3  *****************
 * User: Szak         Date: 3/30/03    Time: 5:51p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/XTVFS/Inc
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 3/30/03    Time: 10:03a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/XTVFS/Inc
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 3/27/03    Time: 3:09p
 * Created in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/XTVFS/Inc
 * 
 * *****************  Version 62  *****************
 * User: Szak         Date: 11/26/02   Time: 9:04
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/XTVFS_RB/Inc
 * XTVFS_FS
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 11/11/02   Time: 12:20
 * Created in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/XTVFS_CS/Inc
 * 
 * *****************  Version 60  *****************
 * User: Szak         Date: 8/01/02    Time: 2:16p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 * st_mode flags defined
 * 
 * *****************  Version 59  *****************
 * User: Szak         Date: 6/25/02    Time: 4:12p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/include
 * 
 * *****************  Version 58  *****************
 * User: Szak         Date: 6/19/02    Time: 2:59p
 * Updated in $/NEW/Modules/XTVFS/Inc
 * 
 * *****************  Version 57  *****************
 * User: Szak         Date: 6/19/02    Time: 10:34a
 * Updated in $/NEW/Modules/XTVFS/Inc
 * Ver.14.00.A
 * 
 * *****************  Version 56  *****************
 * User: Szak         Date: 6/17/02    Time: 11:10a
 * Updated in $/NEW/Modules/XTVFS/Inc
 * Document explicit  context functions
 * 
 * *****************  Version 55  *****************
 * User: Szak         Date: 6/12/02    Time: 5:37p
 * Updated in $/NEW/Modules/XTVFS/Inc
 * Ver.12.00.A
 * 
 * *****************  Version 53  *****************
 * User: Szak         Date: 5/28/02    Time: 5:24p
 * Updated in $/NEW/Modules/XTVFS/Inc
 * from XTVFSCN
 * 
 * *****************  Version 49  *****************
 * User: Szak         Date: 2/21/02    Time: 11:44a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Inc
 * Ver.9.00.A
 * 
 * *****************  Version 43  *****************
 * User: Dsalis       Date: 10/16/01   Time: 5:57p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * Inserted #define XTVFS_IsDir  XFS_IsDir
 * 
 * *****************  Version 42  *****************
 * User: Szak         Date: 6/06/01    Time: 3:54p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * From Ver.8.01.b
 * 
 * *****************  Version 43  *****************
 * User: Szak         Date: 5/23/01    Time: 6:40p
 * Updated in $/XTV/XTV_0_5/Experiment/8/XTVFS/Common/Inc
 * Version 8
 * 
 * *****************  Version 40  *****************
 * User: Szak         Date: 4/27/01    Time: 11:01a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/INC
 * Version 7
 * 
 * *****************  Version 36  *****************
 * User: Ofadida      Date: 3/26/01    Time: 3:49p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Inc
 * XTVFS errors where fixed and now ruteun the right values
 * 
 * *****************  Version 33  *****************
 * User: Szak         Date: 1/17/01    Time: 1:04p
 * Updated in $/Backup/Modules/XTVFSX/Common/Inc
 * 64 bit integration
 *
 * *****************  Version 32  *****************
 * User: Szak         Date: 12/19/00   Time: 9:44a
 * Updated in $/Backup/Modules/XTVFSX/Common/Inc
 * Check for Init have been called
 *
 * *****************  Version 31  *****************
 * User: Szak         Date: 12/14/00   Time: 2:37p
 * Updated in $/Backup/Modules/XTVFSX/Common/Inc
 * Init / Flush / Dirty stuff checked on PC
 *
 * *****************  Version 30  *****************
 * User: Szak         Date: 12/11/00   Time: 2:03p
 * Updated in $/Backup/Modules/XTVFSX/Common/Inc
 * XTVFS_setReachedMinNotify chnged
 *
 * *****************  Version 28  *****************
 * User: Szak         Date: 12/11/00   Time: 1:56p
 * Updated in $/Backup/Modules/XTVFSX/Common/Inc
 * Get rid of Byte
 *
 * *****************  Version 27  *****************
 * User: Szak         Date: 12/10/00   Time: 3:47p
 * Updated in $/Backup/Modules/XTVFSX/Common/Inc
 * XTVFS_Init added
 *
 * *****************  Version 26  *****************
 * User: Szak         Date: 12/05/00   Time: 9:56a
 * Updated in $/Backup/Modules/XTVFSX/Common/Inc
 * Integer IO size
 *
 * *****************  Version 25  *****************
 * User: Szak         Date: 11/19/00   Time: 2:55p
 * Updated in $/XTV/XTVFS/XTVFSX
 * Clean up non existing errors
 *
 * *****************  Version 24  *****************
 * User: Szak         Date: 11/13/00   Time: 11:01a
 * Updated in $/XTV/XTVFS/XTVFSX
 * XTVFS_GetContiguousAllocatedBlocks fix + fragment disk tool +
 * partitioning merge from CAD1/Devided
 *******************************************************************/
#ifndef H_XTVFSAPI
#define H_XTVFSAPI

#ifdef __cplusplus
extern "C" {
#endif

/**********************************************\
INCLUDE FILES
\**********************************************/
#include "xtvtypes.h"
#include "powerstate.h"

/**********************************************\
DEFINITIONS
\**********************************************/
#define XTVFS_64
#define XTVFS_VERSION_STR "16.b."

#define FILENAMESIZE    200
#define EMAXPATH        200  /* Maximum path length. Change if you like */

typedef struct
{										/* disk free space information */
  XI64 diskfreespace;					/* Disk free space */
  XI64 disktotalspace;					/* Disk total space */
}XTVFSSpaceInfo;

typedef struct
{										/* disk hidden space information */
  XI64 totalReleasedSpace;				/* Total released disk space (the sum of all releases) */
  XI64 hiddenSpace;					    /* Original hidden disk space */
}XTVFSHiddenSpaceInfo;


typedef struct datestr {
        short date;						/* (word) ( ((year - 1980) << 9) | (month << 5) | day); month : 1 - 12, day: 1 - 31 */
        short time;						/* (word) ( (hour << 11) | (minute << 5) | sec) */
        } DATESTR;
typedef int             Nboolean;

typedef int             xtvfsFile;        /* File handler */

/*typedef XSTATUS         XTVFSSTATUS; */ /* Status response */
typedef long            xtvfsMode;        /* Mode flags for open file */
typedef unsigned char   XTVFS_Trans;      /* Transaction handler */
typedef struct _XTVFSFileStatus           /* File status object */
{
    int st_dev;                           /* (drive number, xtvfs) */
    int st_ino;                           /* inode number (0) */
    long st_mode;                         /* (see S_xxxx below) */
    int st_nlink;                         /* (always 1) */
    int st_rdev;                          /* (drive number, rtfs) */
    XI64   st_size;                       /* file size, in bytes */
    DATESTR  st_atime;                    /* last access (all times are the same) */
    DATESTR  st_mtime;                    /* last modification */
    DATESTR  st_ctime;                    /* last file status change */
    long    st_blksize;                   /* optimal blocksize for I/O (cluster size) */
    long    st_blocks;                    /* blocks allocated for file */
    char   fattribute;                    /* File attributes - DOS attributes (non standard but useful) */
} XTVFSFileStatus;

/* Values for the st_mode field */
#define S_IFDIR  0040000		/* directory */
#define S_IFREG  0100000		/* regular file */
#define S_IWRITE 0000400		/* Write permitted  */

typedef long            LBA;

typedef struct _xtvfsStatusObject {			/* File Status object */
        char    fname[9];					/* Null terminated file name */
        char    fext[4];					/* File extention */
        char    lfname[FILENAMESIZE];       /* Long file name  */
        char    filename[15];				/* Null terminated file.ext */
        XUCHAR    fattribute;				/* File attributes */
        XUSHORT    ftime;					/* time & date lastmodified.  */
        XUSHORT    fdate;					/* See DATESTR definition */
        XI64	fsize;						/* File size */
        /* INTERNAL, private part */
        int     context;
        char    pname[9];           
        char    pext[4];
        char    path[EMAXPATH];
        void   *pobj;                 
        void   *pmom;                 
        } xtvfsStatusObject;

typedef struct _xtvfsFileSystem {
    unsigned char   letter;
    } xtvfsFileSystem;

typedef int (*XTVENUMCB)(					/* XTVFS_Enumerate callback function. If it returns non-zero, Enumeration stops with XTVFS_ERROR error state */
				char*				path,	/* in, path of found file */
				xtvfsStatusObject*	pstat	/* in, found file status */
				);  
typedef void (*XTVFSDMACB)(int *numblocks); /* XTVFS_GetFreeContiguousBlocks & XTVFS_GetContiguousAllocatedBlocks callback function*/
                                             
typedef void (*XTVMinNotifyCB)(void);       /* XTVFS_ReachedMin callback function */

/*-----------------21/02/2000 10:33PM---------------
 * xtvfsMode constants
 * --------------------------------------------------*/
/* Next two modes affect only file creation: */
#define XFS_MODE_READ       0x00000001      /* 	All next calls to XTVFS_Open for this file should be with XFS_MODE_RD_ONLY flag */
#define XFS_MODE_WRITE      0x00000002      /* Default mode. Next calls to XTVFS_Open for this file could be with XFS_MODE_WR_ONLY or XFS_MODE_RDWR flag.  */
#define XFS_MODE_CREATE     0x00000004      /* Create file if it isn't exist*/
#define XFS_MODE_APPEND     0x00000008      /* Append to the file end. */
#define XFS_MODE_WR_ONLY    0x00000010      /* Open for write only.         */
#define XFS_MODE_RD_ONLY    0x00000020      /* Open for read only.          */
#define XFS_MODE_EXCLUSIVE  0x00000040      /* Open exclusively - no share. */
#define XFS_MODE_RDWR       0x00000080      /* Read/Write access allowed.   */
#define XFS_MODE_JOURNAL    0x00000100      /* Allow journaling.            */
#define XFS_MODE_VFS        0x00000200      /* Video file type.             */
#define XFS_MODE_DFS        0x00000400      /* Data file type.              */
#define XFS_MODE_LOOPING    0x00000800      /* Circular file support.       */
#define XFS_MODE_TRUNCATE   0x00001000      /* Erase contents of the file on open */

typedef enum xfs_seek_mode
{
	XFS_SEEK_MODE_SET = 0,  /* offset from begining of file */
	XFS_SEEK_MODE_CUR = 1,  /* offset from current file pointer */
	XFS_SEEK_MODE_END = 2	/* offset from end of file */
} XFS_SEEK_MODE;
#define XTVFS_MODULE_NUMBER 1		/* module number in XTVFS_ERR macro */
#define ILLEGAL_CONTEXT		(-1)	/* context should be defined by task ID */

 /*-----------------21/02/2000 10:41PM---------------
 * XTVFSSTATUS constants
 * --------------------------------------------------*/
#define XTVFS_ERR(num)		(num?(num == 0xFFFFFFFF ? XTVFS_ERROR : X_ERR_CREATE(XTVFS_MODULE_NUMBER,num,txt)) : XTVFS_SUCCEED)
typedef enum xtvfsstatus
{
	XTVFS_SUCCEED		=   0x00,
	XTVFS_ERROR			=   X_ERROR,
						
	XTVFS_E_NOENT		=   XTVFS_ERR(2),				/* File not found or path to file not found*/
	XTVFS_E_NO_MEM		=   XTVFS_ERR(3),				/* Out of Static memory*/
	XTVFS_E_HANDLE		=   XTVFS_ERR(9),				/* Invalid file handle*/
	XTVFS_E_ACCESS		=   XTVFS_ERR(13),				/* Attempt to open a read only file or a special (directory)*/
	XTVFS_E_EXIST		=   XTVFS_ERR(17),				/* File or directory creation was asked, but it already exists */
	XTVFS_E_INVAL		=	XTVFS_ERR(22),				/* Seek to negative file pointer attempted.*/
	XTVFS_E_MFILE		=	XTVFS_ERR(24),				/* No file descriptors available (too many files open)*/
	XTVFS_E_NOSPC		=   XTVFS_ERR(28),				/* Write failed. Presumably because of no space*/
	XTVFS_E_SHARE		=   XTVFS_ERR(30),				/* Open failed due to sharing */
	XTVFS_E_DEVICE		=	XTVFS_ERR(31),				/* No Valid Disk Present */
	XTVFS_E_BADDIR		=	XTVFS_ERR(32),				/* DELTREE -- Directory structure corrupt */
	XTVFS_E_ARGUMENT	=	XTVFS_ERR(33),				/* wrong parameters */
	XTVFS_E_HARDWARE	=	XTVFS_ERR(34),				/* hardware error */
	XTVFS_E_PARTITION	=	XTVFS_ERR(35),				/* partition table error */
	XTVFS_DATA_LOST 	=	XTVFS_ERR(36),				/* possible data lost */
	XTVFS_FORMATED		=	XTVFS_ERR(37),				/* Disk was reformated */
	XTVFS_E_INIT		=	XTVFS_ERR(38),				/* Disk was not initialized */
	XTVFS_E_EOF	    	=	XTVFS_ERR(39),		    	/* End of file was reached */
	XTVFS_E_BOF	    	=	XTVFS_ERR(40),		    	/* Beginning of file was reached */
	XTVFS_E_POWER    	=	XTVFS_ERR(41)		    	/* Disc IO operations are prohibited in the current power state */
} XTVFSSTATUS; 

/*-----------------21/02/2000 11:23PM---------------
 * match_flags constants
 * --------------------------------------------------*/
#define XTVFS_MATCH_DIR     0x00000001      /* Select directory entries */
#define XTVFS_MATCH_VOL     0x00000002      /* Select volume labels     */
#define XTVFS_MATCH_FILES   0x00000004      /* Select file names        */
#define XTVFS_MATCH_DOT     0x00000008      /* Select then entry ".". XTVFS_MATCH_DIR must be true also. */
#define XTVFS_MATCH_DOTDOT  0x00000010      /* Select then entry "..". XTVFS_MATCH_DIR must be true also.*/

/**********************************************\
FUNCTIONS PROTOTYPES
\**********************************************/
/*-----------------20/02/2000 1:54PM----------------
 * Files related API's
 * --------------------------------------------------*/
#define		XTVFS_Open	XFS_Open 
XTVFSSTATUS XFS_Open(						/* Open file */
				char*			filename,	/* in, The name of the recorded file to open */
				xtvfsMode		mode,		/* in, mode of the file to open */
				XI64*			pfilesize,	/* for future use */
				xtvfsFile*		handle		/* out, file handle of the opened file */
				);
int         XTVFS_Read(						/* Reads a designated number of bytes from a file. Returns actual number of readen bytes */
				xtvfsFile	handle,			/* in, The file handle */
				char*		buffer,			/* out, array that obtains the data from the file */
				int			numbytes		/* in, total number of bytes to read */
				);
int         XTVFS_Write(					/* Writes a designated number of bytes to file. Returns actual number of written bytes */
				xtvfsFile	handle,			/* in, The file handle */
				char*		buffer,			/* in, data to be written into the file */
				int			numBytes,		/* in, number of bytes to be written into the file */
				XTVFS_Trans trans_handle	/* for future use. Set it to -1 */
				);
XTVFSSTATUS XTVFS_ReadEx(					/* Reads a designated number of bytes from a file. Returns error state */
				xtvfsFile	handle,			/* in, The file handle */
				char*		buffer,			/* out, array that obtains the data from the file */
				int			numbytes,		/* in, number of bytes to be written into the file */
				int*		pbytesRead		/* out, actual number of readen bytes */
				);
XTVFSSTATUS XTVFS_WriteEx(					/* Writes a designated number of bytes to file. Returns error state */
				xtvfsFile	handle,			/* in, The file handle */
				char*		buffer,			/* in, data to be written into the file */
				int			numBytes,		/* in, number of bytes to be written into the file */
				int*		pbytesWritten	/* out, actual number of written bytes */
				);
XTVFSSTATUS XTVFS_Seek(						/* move to a specific offset in the file */
				xtvfsFile		handle,		/* in, The file handle */
				XI64*			offset,		/* in, position (relative to origin) to move to */
				XFS_SEEK_MODE	origin,		/* in, origin from which to search for the offset */
				XI64*			newOffset	/* out, new offset relative to file start that was reached */
				);
XTVFSSTATUS XTVFS_SetSize(					/* Changes the size of a file */
				xtvfsFile	handle,			/* in, The file handle */
				XI64*		psize			/* in, the new file size */
				);
XTVFSSTATUS XTVFS_GetSize(					/* inqire file size */
				xtvfsFile	handle,			/* in, The file handle */
				XI64*		psize			/* out, the file size */
				);
XTVFSSTATUS XTVFS_CutFromHead(				/* Remove beginning of the file */
				xtvfsFile	handle,			/* in, The file handle */
				XULONG		size			/* in, number of sectors to remove */
				);
XTVFSSTATUS XTVFS_FileDivide(					/* cut head of the file and save it to the new file */
				xtvfsFile		handle,			/* in. handle of file to be devided */ 
				XULONG			size,			/* in, size of head of the file to be written to new file */
				char*			newFileName	/* in, the name of the new file, where to write the head of the file */	
				);
XTVFSSTATUS XTVFS_Close(					/* close the file */
				xtvfsFile	handle			/* in, The file handle */
				);
XTVFSSTATUS XTVFS_Flush(					/* flush cached in the RAM data of file to the disk */
				xtvfsFile	handle			/* in, The file handle. If handle is equal to (-1), all cached data will be flushed */
				);
XTVFSSTATUS XTVFS_GetMinOffset(					/* flush cached in the RAM data of file to the disk */
				xtvfsFile	handle,				/* in, The file handle. If handle is equal to (-1), all cached data will be flushed */
				XI64*		pnumbytes			/* out, minimal offset off file */
				);

XTVFSSTATUS XTVFS_GetFreeContiguousBlocks(			/* Allocates free contiguous blocks for a file */
				xtvfsFile		handle,				/* in, The file handle */
				XI64*			pnumbytes,			/* in, number of bytes to be allocated */
				LBA*			lba,				/* out, LBA of allocated region */
				XTVFSDMACB		pdmacompletecb		/* for future use, set it to -1 */
				);
XTVFSSTATUS XTVFS_GetContiguousAllocatedBlocks(		/* inqire LBA of contiguous region of the file */
				xtvfsFile		handle,				/* in, The file handle */
				XI64*			offset,				/* in, region offset from the beginning of the file */
				XI64*			pnumbytes,			/* in/out, the number of required/available bytes */
				LBA*			lba,				/* out, LBA of requested region */
				XTVFSDMACB		pdmacompletecb		/* for future use, set it to -1 */
				);

XTVFSSTATUS XTVFS_Delete(							/* Deletes a file. */
				char*		fileName				/* in, The name of the file to delete */
				);
XTVFSSTATUS XTVFS_Rename(							/* Renames a file with a new name */
				char*		oldFileName,			/* in, The name of the file to be renamed */
				char*		newFileName				/* in, The new name for the file */
				);
XTVFSSTATUS XTVFS_stat(								/* inqire the file attributes */
				char*			filename,			/* in, The name of the file */
				XTVFSFileStatus* info				/* out, file attribute information */
				);
/*-----------------20/02/2000 1:55PM----------------
 * Directory related API's
 * --------------------------------------------------*/
XTVFSSTATUS XTVFS_MkDir(							/* Creates a subdirectory */
				char*		path					/* in, The path for the new directory */
				);
XTVFSSTATUS XTVFS_RmDir(							/* Removes a directory */
				char*		path					/* in, The path for the directory to be removed */
				);
#define XTVFS_IsDir  XFS_IsDir						
XTVFSSTATUS XFS_IsDir(								/* Tests if a path is a directory */
				char*		path,					/* in, The path to be tested */
				Nboolean*	b_dir					/* out, TRUE if it is a directory; otherwise FALSE */
				);
XTVFSSTATUS XTVFS_setCWD(							/* Sets the path to the current working directory */
				char*		path					/* in, the path to be set */
				);
XTVFSSTATUS XTVFS_getCWD(							/* Retrieves the path of the current working directory */
				char*		path					/* out, the path of the current working directory */
				);
XTVFSSTATUS XTVFS_GFirst(							/* Starts directory enumeration. Returns the first entry in the directory */
				xtvfsStatusObject*	statobj,		/* out, the first directory entry information. */
				char*				pattern			/* in, The pattern which contains both a path specifier and a search pattern, i.e.: "A:\BIN\UU*.*" or "*.*" */
				);									/* After calling XTVFS_GFirst, resources must be freed by calling XTVFS_GDone */

XTVFSSTATUS XTVFS_GNext(							/* Continues with the directory search initiated by XTVFS_GFirst */
				xtvfsStatusObject*	statobj			/* in/out, directory entry information, returned by XTVFS_GFirst or previous call to XTVFS_GNext*/
				);
XTVFSSTATUS XTVFS_GDone(							/* Frees XTVFS_GNext and XTVFS_GFirst resources */
				xtvfsStatusObject*	statobj			/* in, directory entry information, returned by XTVFS_GFirst or XTVFS_GNext*/
				);
XTVFSSTATUS XTVFS_Enumerate(						/* Enumerates directory and allows a callback routine to process each file */
				char*				root_search,	/* in, Directory to enumerate */
				int					match_flags,	/* in, ORed criteria flags for matching files: XTVFS_MATCH_DIR, XTVFS_MATCH_FILES, ... */
				char*				match_pattern,	/* in, Standard wildcard pattern for matching*/
				int					maxdepth,		/* in, Maximum depth of the traversal. Set to 1 to scan only one level.*/
				XTVENUMCB			pxtvenumcb		/* in, The user callback function*/
				);
/* 
	EXPLICIT CONTEXT FUNCTIONS: 

	Context defines current working directory and last error. 
	All operations with file handle are done in the context, file was opened in.  
	Simularly XTVFS_GNext and XTVFS_GDone are executed in the context of XTVFS_GFirst or XTVFS_GFirstEx
	context = ILLEGAL_CONTEXT means context is implicitly defined by task ID 
*/
XTVFSSTATUS XTVFS_OpenContext(					/* Open a new context */
				int*			context			/* out, context handle */
				);
XTVFSSTATUS XTVFS_CloseContext(					/* Free context */
				int				context			/* in, context handle */
				);
XTVFSSTATUS XTVFS_GetContextError(				/* returnes last error for context */
				int			context				/* in, context handle */
				);
XTVFSSTATUS XTVFS_OpenEx(						/* Open file in context */
				char*		filename,			/* in, The name of the recorded file to open */
				xtvfsMode	mode,				/* in, mode of the file to open */
				XI64*		pfilesize,			/* for future use */
				xtvfsFile*	handle,				/* out, file identifier of the opened file */
				int			context				/* in, context  handle, in which file to be opened */
				);
XTVFSSTATUS XTVFS_DeleteEx(						/* Delete file in context */
				char*		fileName,			/* in, The name of the recorded file to open */
				int			context				/* in, context  handle, in which file to be opened */
				);
XTVFSSTATUS XTVFS_RenameEx(						/* Rename file in context */
				char*		oldFileName,		/* in, The name of the file to be renamed */
				char*		newFileName,		/* in, The new name for the file */
				int			context				/* in, context handle, in which file to be renamed */
				);
XTVFSSTATUS XTVFS_StatEx(						/* inqire the file attributes */
				char*			 filename,		/* in, The name of the file */
				XTVFSFileStatus* info,			/* out, file attributes */
				int				 context		/* in, context handle */
				);
XTVFSSTATUS XTVFS_MkDirEx(						/* Creates a subdirectory. */
				char*			path,			/* in, The path for the new directory */
				int				context			/* in, context handle */
				);
XTVFSSTATUS XTVFS_RmDirEx(						/* Removes a directory */
				char*			path,			/* in, The path for the directory to be removed */
				int				context			/* in, context handle */
				);
XTVFSSTATUS XTVFS_GFirstEx(						/* Starts directory enumeration. Returns the first entry in the directory */
				xtvfsStatusObject*	statobj,	/* out, directory entry information. */
				char*				pattern,	/* in, The pattern which contains both a path specifier and a search pattern: "A:\BIN\UU*.*" or "*.*" */
				int					context		/* in, context handle */
				);								/* After calling XTVFS_GFirst, resources must be freed by calling XTVFS_GDone */

XTVFSSTATUS XTVFS_EnumerateEx(					/* Enumerates directory and allows a callback routine to process each file */
				char*			root_search,	/* in, Directory to enumerate */
				int				match_flags,	/* in, ORed criteria flags for matching files: XTVFS_MATCH_DIR, XTVFS_MATCH_FILES, ... */  
				char*			match_pattern,	/* in, Standard wildcard pattern for matching*/
				int				maxdepth,		/* in, Maximum depth of the traversal. Set to 1 to scan only one level.*/
				int				context,		/* in, context handle*/
				XTVENUMCB		pxtvenumcb		/* in, The user callback function*/
				);
XTVFSSTATUS XTVFS_setContextCWD(				/* Sets the path to the current working directory */
				int				context,		/* in, context handle */
				char*			path			/* in, the path to be set */
				);
XTVFSSTATUS XTVFS_getContextCWD(				/* Retrieves the path of the current working directory */
				int				context,		/* in, context handle */
				char*			path			/* out, the path of the current working directory */
				);
/*-----------------20/02/2000 1:55PM----------------
 * General API's
 * --------------------------------------------------*/
XTVFSSTATUS XTVFS_Init(void);					/* This function is called when turning on the Set Top box, before any other XTVFS function. It mounts and checks the disk */

XTVFSSTATUS XTVFS_ShutDown(void);               /* Shutdown the XTVFS. After calling this function, the box must be reboot */

XTVFSSTATUS XTVFS_DiskFreeSpace(				/* Calculates the amount of free disk space */
				char*			drive,			/* in, The name of the drive to be checked for free disk space, i.e "A:" */
				XTVFSSpaceInfo*	diskInfo		/* out, free disk space information */
				);
XTVFSSTATUS XTVFS_GetTotalReleasedDiskSpace(	/* Gets the hidden space and total amount of released disk space
											       (the sum of all releases) */
				char*				    drive,	/* in, The name of the drive to be checked for free disk space, i.e "A:" */
				XTVFSHiddenSpaceInfo *	hiddenSpaceInfo	/* out, hidden space information */
				);
XTVFSSTATUS XTVFS_GetNumFilesystem(				/* Query the number of file systems on the disk */
				int*			num				/* out, the number of file systems on the disk, currently always 1 */
				);
XTVFSSTATUS XTVFS_GetFileSystem(				/* Is not implemented */
				int					index,
				xtvfsFileSystem*	fs
				);
XTVFSSTATUS XTVFS_setReachedMinNotify(			/* Is not implemented */
				XI64*				minDiskSpace, 
				XTVMinNotifyCB		pXTVMinNotify
				);
XTVFSSTATUS XTVFS_ClaimDiskAccess(void);		/* Requests exclusive access to a disk for a third party (i.e. record and play drivers or an additional file system on the same hard drive). */
XTVFSSTATUS XTVFS_ReleaseDiskAccess(void);		/* Releases exclusive access to a disk. Should be called after XTVFS_ClaimDiskAccess */
XTVFSSTATUS XTVFS_Format(						/* Formats a given disk according to its size as a single partitioned disk */
				char *drive						/* The name of the drive to format. Currently only "A:" is supported */
				);
XTVFSSTATUS XTVFS_GetLastError(void);			 /* returnes last error for current task */
XTVFSSTATUS XTVFS_CreateTransaction(XTVFS_Trans *phandle);	/* Is not implemented */
XTVFSSTATUS XTVFS_CloseTransaction(XTVFS_Trans handle);		/* Is not implemented */

/* power state functions */
				
XTVFSSTATUS XTVFS_SetPowerState(					/* change power state */
				char			*driveName,		/* "a" */
				XTV_POWER_STATE powerState
				); 
XTVFSSTATUS XTVFS_GetPowerState(					/* power state query */
				char			*driveName,		/* "a" */
				XTV_POWER_STATE *powerState
				); 			
typedef void (*XTVFS_POWER_STATE_CHANGED_NOTIFY)(	/* callback function to inform about power state change */
				char			*driveName,		/* "a" */
				XTV_POWER_STATE powerState			/* new power state */
				);
				/* ask XTVFS to call callback on every power state change */ 
XTVFSSTATUS XTVFS_AttachPowerObserver(XTVFS_POWER_STATE_CHANGED_NOTIFY callback);
				/* ask XTVFS which power states are supported */ 
XTVFSSTATUS XTVFS_GetAvailablePowerStates(
				char			*driveName,		/* "a" */
				int				*powerStates		/* out, ORed supported power states */
				); 

				/* returns 1 if powerState enables IO operations, 0 otherwise */
int XTVFS_PowerReady(
				char			*driveName,		/* "a" */
				XTV_POWER_STATE powerState
				); 

/* HD health check functions */

/*****************************************************************************\
 callback function prototype, called by XTVFS_TestExecuteOnDisk on test end or abort 
\*****************************************************************************/
typedef void (*XTVFS_TestCallback)(
		char* 	drive_id,		/* in, The name of the checked drive, i.e "A:" */
		int		test_id,		/* in, test ID, XHddTest_TestType */
		void	*outParams		/* in, pointer received from XHddLowTestExecuteOnDisk, filled with results */
		);

/*****************************************************************************\
	executes test
	if callback == 0 or test == XHDDTEST_TESTS_SUPPORTED, function is syncronous
	else checks parameters 
		if something wrong - return XTVFS_ERROR
		else function is asyncronous, returns immediately XTVFS_SUCCEED and calls callback on test end or abort 
\*****************************************************************************/
XTVFSSTATUS  XTVFS_TestExecuteOnDisk (
		char*				drive_id,		/* in, The name of the drive to be checked , i.e "A:" */
		int					test,			/* test to be run, XHddTest_TestType */
		void				*inParams,		/* depends on test */
		void				*outParams,		/* depends on test */
		XTVFS_TestCallback	callback		/* function to be called on test end */
		);

/*****************************************************************************\
Aborts test. 
Return XTVFS_SUCCEED if *result = XHDDTEST_ABORTED or *result =  XHDDTEST_NOT_ABORTED
Return XTVFS_ERROR if *result = XHDDTEST_NO_TEST_RUN or *result =  XHDDTEST_ABORT_ERROR
XTVFS_SUCCEED should be returned before callback call.
\*****************************************************************************/
XTVFSSTATUS  XTVFS_TestAbort(
		char*					drive_id,	/* in, The name of the checked drive, i.e "A:" */
		int						*result		/* out, result code, XHddTest_AbortResult */
		);

/*****************************************************************************\
  gets info of type infoType, synchronous
\*****************************************************************************/
XTVFSSTATUS  XTVFS_TestGetInfo (
		char*				drive_id,		/* in, The name of the drive to be inquired, i.e "A:" */
		int					infoType,		/* what info to get,XHddTest_InfoType */
		void				*inParams,		/* depends on test */
		void				*outParams		/* depends on test */
		);
/****************************/
/* XTVFS observer interface */
/****************************/
/* XTVFS events IDs for Observer registration and notification */
typedef enum xtvfs_event_tag
{
	XTVFS_EVENT_MOUNT			= 1,  /* after XTVFS mount*/
	XTVFS_EVENT_UMOUNT			= 2  /* before XTVFS unmount */
} XTVFS_EVENT;

/*---------------------------------------------------------------------------*/
typedef void (*XTVFS_ObserverNotify)(char* drive, XTVFS_EVENT event);
/*!<
  \Description: callback function for XTVFS Observer notification.
  \Parameters: 
	  \- drive :			Drive: "A:", "B:",... . (drive name in callback always in upper case)
      \- event : Event ID.
\*---------------------------------------------------------------------------*/

/*===========================================================================*/
XTVFSSTATUS XTVFS_ObserverRegister(char* drive, int eventMask, XTVFS_ObserverNotify callback, int* observerHandle);
/*!<
  \Description: Register Observer of XTVFS to receive XTVFS events notifications. If you want to change the existing 
				Observer events mask, unregister it and register it with new events mask.
  \Parameters: 
	  \- drive :			Drive: "a:", "b:",... . "*" means any drive
      \- eventMask :		in, ORed elements of XTVFS_EVENT enumeration for events, the observer wants to be notified of.
      \- callback :			in, Observer function to be called by XTVFS on any of registered events 	
      \- observerHandle :	out. The observer handle, to be used in XTVFS_ObserverUnRegister function.
  \Returns: XTVFS_SUCCEED if OK, otherwise if error.
\*===========================================================================*/
/*===========================================================================*/
XTVFSSTATUS XTVFS_ObserverUnRegister(int observerHandle);
/*!<
  \Description: Unregister Observer of XTVFS. It stop receiving XTVFS events notifications.
  \Parameters: 
      \- observerHandle : in, The handle of the observer, to be unregistered 
  \Returns: XTVFS_SUCCEED if OK, otherwise if error.
\*===========================================================================*/

#ifdef __cplusplus
}
#endif

#endif            /* H_XTVFSAPI */












