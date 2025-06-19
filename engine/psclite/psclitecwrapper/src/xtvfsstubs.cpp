/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  XTVFSstubs.c
*  Author              :  ibriskma
*  Originated          :  2005/05/19 15:22:44 GMT
*
******************************************************************************/
#if (defined(BCM_MIPS32) && defined(__cplusplus)) ||((defined(ST20ICC) && defined(__cplusplus)) || (!defined(ST20ICC) && !defined(BCM_MIPS32) )) 
extern "C" 
{
#include "xtvtypes.h"

#define EMAXPATH        200  /* Maximum path length. Change if you like */
#define FILENAMESIZE    200
#define XTVFS_MODULE_NUMBER 1		/* module number in XTVFS_ERR macro */
#define XTVFS_ERR(num)		(num?(num == 0xFFFFFFFF ? XTVFS_ERROR : X_ERR_CREATE(XTVFS_MODULE_NUMBER,num,txt)) : XTVFS_SUCCEED)

typedef enum xtvfsstatus
{
	XTVFS_SUCCEED		=   0x00,
	XTVFS_ERROR			=   XSTATUS_ERROR,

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

typedef long            xtvfsMode;        /* Mode flags for open file */
typedef int             xtvfsFile;        /* File handler */
typedef unsigned char   XTVFS_Trans;      /* Transaction handler */
typedef long            LBA;
typedef int             Nboolean;

typedef enum xfs_seek_mode
{
	XFS_SEEK_MODE_SET = 0,  /* offset from begining of file */
	XFS_SEEK_MODE_CUR = 1,  /* offset from current file pointer */
	XFS_SEEK_MODE_END = 2	/* offset from end of file */
} XFS_SEEK_MODE;

/* possible power states */
typedef enum xtv_power_state{
	E_XTV_POWER_STATE_TRANSITION = 0,
	E_XTV_POWER_STATE_ON		= 0x01,
	E_XTV_POWER_STATE_OFF		= 0x02,
	E_XTV_POWER_STATE_IDLE		= 0x04,
	E_XTV_POWER_STATE_STAND_BY	= 0x08,
	E_XTV_POWER_STATE_SLEEP		= 0x10
} XTV_POWER_STATE;

enum XTVMA_OFFSET_ORIGIN {                  /* Offset origin */
	XTVMA_FromStart	= 0,                    /* From Start of the recording */
	XTVMA_FromEnd	= 2                     /* From End of the recording */
};

typedef void (*XTVFS_POWER_STATE_CHANGED_NOTIFY)(	/* callback function to inform about power state change */
				char			*driveName,		/* "a" */
				XTV_POWER_STATE powerState			/* new power state */
				);

typedef void (*XTVFSDMACB)(int *numblocks); /* XTVFS_GetFreeContiguousBlocks & XTVFS_GetContiguousAllocatedBlocks callback function*/

typedef struct datestr {
        short date;						/* (word) ( ((year - 1980) << 9) | (month << 5) | day); month : 1 - 12, day: 1 - 31 */
        short time;						/* (word) ( (hour << 11) | (minute << 5) | sec) */
        } DATESTR;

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

typedef int (*XTVENUMCB)(					/* XTVFS_Enumerate callback function. If it returns non-zero, Enumeration stops with XTVFS_ERROR error state */
				char*				path,	/* in, path of found file */
				xtvfsStatusObject*	pstat	/* in, found file status */
				);

typedef struct
{										/* disk free space information */
  XI64 diskfreespace;					/* Disk free space */
  XI64 disktotalspace;					/* Disk total space */
}XTVFSSpaceInfo;

/* Detailed disk free space information */
typedef struct
{										/* Disk free space information */
  XI64 DiskActualFreeSpace;				/* Disk actual free space */
  XI64 DiskExpectedFreeSpace;           /* Disk expected free space */
  XI64 DiskFreeSinglesSpace;            /* Disk singles free clusters space */
  XI64 DiskTotalSpace;					/* Disk total space */
}XTVFSDetailedSpaceInfo;

typedef struct _xtvfsFileSystem {
    unsigned char   letter;
    } xtvfsFileSystem;

typedef void (*XTVMinNotifyCB)(void);       /* XTVFS_ReachedMin callback function */

#define		XTVFS_Open	XFS_Open
XTVFSSTATUS XFS_Open(						/* Open file */
				char*			filename,	/* in, The name of the recorded file to open */
				xtvfsMode		mode,		/* in, mode of the file to open */
				XI64*			pfilesize,	/* for future use */
				xtvfsFile*		handle		/* out, file handle of the opened file */
				)
{
 return XTVFS_SUCCEED;
}

int         XTVFS_Read(						/* Reads a designated number of bytes from a file. Returns actual number of readen bytes */
				xtvfsFile	handle,			/* in, The file handle */
				char*		buffer,			/* out, array that obtains the data from the file */
				int			numbytes		/* in, total number of bytes to read */
				)
{
 return XTVFS_ERROR;
}

int         XTVFS_Write(					/* Writes a designated number of bytes to file. Returns actual number of written bytes */
				xtvfsFile	handle,			/* in, The file handle */
				char*		buffer,			/* in, data to be written into the file */
				int			numBytes,		/* in, number of bytes to be written into the file */
				XTVFS_Trans trans_handle	/* for future use. Set it to -1 */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_RequiredAlignment(XULONG* pReqAlign, XULONG* pSectorSize)
{
     return XTVFS_SUCCEED;
}
XTVFSSTATUS XTVFS_ReadEx(					/* Reads a designated number of bytes from a file. Returns error state */
				xtvfsFile	handle,			/* in, The file handle */
				char*		buffer,			/* out, array that obtains the data from the file */
				int			numbytes,		/* in, number of bytes to be written into the file */
				int*		pbytesRead		/* out, actual number of readen bytes */
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_WriteEx(					/* Writes a designated number of bytes to file. Returns error state */
				xtvfsFile	handle,			/* in, The file handle */
				char*		buffer,			/* in, data to be written into the file */
				int			numBytes,		/* in, number of bytes to be written into the file */
				int*		pbytesWritten	/* out, actual number of written bytes */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_Seek(						/* move to a specific offset in the file */
				xtvfsFile		handle,		/* in, The file handle */
				XI64*			offset,		/* in, position (relative to origin) to move to */
				XFS_SEEK_MODE	origin,		/* in, origin from which to search for the offset */
				XI64*			newOffset	/* out, new offset relative to file start that was reached */
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_SetSize(					/* Changes the size of a file */
				xtvfsFile	handle,			/* in, The file handle */
				XI64*		psize			/* in, the new file size */
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_GetSize(					/* inqire file size */
				xtvfsFile	handle,			/* in, The file handle */
				XI64*		psize			/* out, the file size */
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_CutFromHead(				/* Remove beginning of the file */
				xtvfsFile	handle,			/* in, The file handle */
				XULONG		size			/* in, number of sectors to remove */
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_FileDivide(					/* cut head of the file and save it to the new file */
				xtvfsFile		handle,			/* in. handle of file to be devided */
				XULONG			size,			/* in, size of head of the file to be written to new file */
				char*			newFileName	/* in, the name of the new file, where to write the head of the file */
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_Close(					/* close the file */
				xtvfsFile	handle			/* in, The file handle */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_Flush(					/* flush cached in the RAM data of file to the disk */
				xtvfsFile	handle			/* in, The file handle. If handle is equal to (-1), all cached data will be flushed */
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_GetMinOffset(					/* flush cached in the RAM data of file to the disk */
				xtvfsFile	handle,				/* in, The file handle. If handle is equal to (-1), all cached data will be flushed */
				XI64*		pnumbytes			/* out, minimal offset off file */
				)
{
 return XTVFS_ERROR;
}


XTVFSSTATUS XTVFS_GetFreeContiguousBlocks(			/* Allocates free contiguous blocks for a file */
				xtvfsFile		handle,				/* in, The file handle */
				XI64*			pnumbytes,			/* in, number of bytes to be allocated */
				LBA*			lba,				/* out, LBA of allocated region */
				XTVFSDMACB		pdmacompletecb		/* for future use, set it to -1 */
				)
{
 return XTVFS_ERROR;
}


XTVFSSTATUS XTVFS_Delete(							/* Deletes a file. */
				char*		fileName				/* in, The name of the file to delete */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_Rename(							/* Renames a file with a new name */
				char*		oldFileName,			/* in, The name of the file to be renamed */
				char*		newFileName				/* in, The new name for the file */
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_stat(								/* inqire the file attributes */
				char*			filename,			/* in, The name of the file */
				XTVFSFileStatus* info				/* out, file attribute information */
				)
{
 return XTVFS_ERROR;
}

/*-----------------20/02/2000 1:55PM----------------
 * Directory related API's
 * --------------------------------------------------*/
XTVFSSTATUS XTVFS_MkDir(							/* Creates a subdirectory */
				char*		path					/* in, The path for the new directory */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_RmDir(							/* Removes a directory */
				char*		path					/* in, The path for the directory to be removed */
				)
{
 return XTVFS_SUCCEED;
}

#define XTVFS_IsDir  XFS_IsDir
XTVFSSTATUS XTVFS_IsDir(								/* Tests if a path is a directory */
				char*		path,					/* in, The path to be tested */
				Nboolean*	b_dir					/* out, TRUE if it is a directory*/
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_setCWD(							/* Sets the path to the current working directory */
				char*		path					/* in, the path to be set */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_getCWD(							/* Retrieves the path of the current working directory */
				char*		path					/* out, the path of the current working directory */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_GFirst(							/* Starts directory enumeration. Returns the first entry in the directory */
				xtvfsStatusObject*	statobj,		/* out, the first directory entry information. */
				char*				pattern			/* in, The pattern which contains both a path specifier and a search pattern, i.e.: "A:\BIN\UU*.*" or "*.*" */
				)
{
 return XTVFS_SUCCEED;
}
									/* After calling XTVFS_GFirst, resources must be freed by calling XTVFS_GDone */

XTVFSSTATUS XTVFS_GNext(							/* Continues with the directory search initiated by XTVFS_GFirst */
				xtvfsStatusObject*	statobj			/* in/out, directory entry information, returned by XTVFS_GFirst or previous call to XTVFS_GNext*/
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_GDone(							/* Frees XTVFS_GNext and XTVFS_GFirst resources */
				xtvfsStatusObject*	statobj			/* in, directory entry information, returned by XTVFS_GFirst or XTVFS_GNext*/
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_Enumerate(						/* Enumerates directory and allows a callback routine to process each file */
				char*				root_search,	/* in, Directory to enumerate */
				int					match_flags,	/* in, ORed criteria flags for matching files: XTVFS_MATCH_DIR, XTVFS_MATCH_FILES, ... */
				char*				match_pattern,	/* in, Standard wildcard pattern for matching*/
				int					maxdepth,		/* in, Maximum depth of the traversal. Set to 1 to scan only one level.*/
				XTVENUMCB			pxtvenumcb		/* in, The user callback function*/
				)
{
 return XTVFS_SUCCEED;
}

/*
	EXPLICIT CONTEXT FUNCTIONS:

	Context defines current working directory and last error.
	All operations with file handle are done in the context, file was opened in.
	Simularly XTVFS_GNext and XTVFS_GDone are executed in the context of XTVFS_GFirst or XTVFS_GFirstEx
	context = ILLEGAL_CONTEXT means context is implicitly defined by task ID
*/
XTVFSSTATUS XTVFS_OpenContext(					/* Open a new context */
				int*			context			/* out, context handle */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_CloseContext(					/* Free context */
				int				context			/* in, context handle */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_GetContextError(				/* returnes last error for context */
				int			context				/* in, context handle */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_OpenEx(						/* Open file in context */
				char*		filename,			/* in, The name of the recorded file to open */
				xtvfsMode	mode,				/* in, mode of the file to open */
				XI64*		pfilesize,			/* for future use */
				xtvfsFile*	handle,				/* out, file identifier of the opened file */
				int			context				/* in, context  handle, in which file to be opened */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_DeleteEx(						/* Delete file in context */
				char*		fileName,			/* in, The name of the recorded file to open */
				int			context				/* in, context  handle, in which file to be opened */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_RenameEx(						/* Rename file in context */
				char*		oldFileName,		/* in, The name of the file to be renamed */
				char*		newFileName,		/* in, The new name for the file */
				int			context				/* in, context handle, in which file to be renamed */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_StatEx(						/* inqire the file attributes */
				char*			 filename,		/* in, The name of the file */
				XTVFSFileStatus* info,			/* out, file attributes */
				int				 context		/* in, context handle */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_MkDirEx(						/* Creates a subdirectory. */
				char*			path,			/* in, The path for the new directory */
				int				context			/* in, context handle */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_RmDirEx(						/* Removes a directory */
				char*			path,			/* in, The path for the directory to be removed */
				int				context			/* in, context handle */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_GFirstEx(						/* Starts directory enumeration. Returns the first entry in the directory */
				xtvfsStatusObject*	statobj,	/* out, directory entry information. */
				char*				pattern,	/* in, The pattern which contains both a path specifier and a search pattern: "A:\BIN\UU*.*" or "*.*" */
				int					context		/* in, context handle */
				)
{
 return XTVFS_SUCCEED;
}
								/* After calling XTVFS_GFirst, resources must be freed by calling XTVFS_GDone */

XTVFSSTATUS XTVFS_EnumerateEx(					/* Enumerates directory and allows a callback routine to process each file */
				char*			root_search,	/* in, Directory to enumerate */
				int				match_flags,	/* in, ORed criteria flags for matching files: XTVFS_MATCH_DIR, XTVFS_MATCH_FILES, ... */
				char*			match_pattern,	/* in, Standard wildcard pattern for matching*/
				int				maxdepth,		/* in, Maximum depth of the traversal. Set to 1 to scan only one level.*/
				int				context,		/* in, context handle*/
				XTVENUMCB		pxtvenumcb		/* in, The user callback function*/
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_setContextCWD(				/* Sets the path to the current working directory */
				int				context,		/* in, context handle */
				char*			path			/* in, the path to be set */
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_getContextCWD(				/* Retrieves the path of the current working directory */
				int				context,		/* in, context handle */
				char*			path			/* out, the path of the current working directory */
				)
{
 return XTVFS_SUCCEED;
}

/*-----------------20/02/2000 1:55PM----------------
 * General API's
 * --------------------------------------------------*/
XTVFSSTATUS XTVFS_Init(void)
{
 return XTVFS_SUCCEED;
}
					/* This function is called when turning on the Set Top box, before any other XTVFS function. It mounts and checks the disk */

XTVFSSTATUS XTVFS_DiskFreeSpace(				/* Calculates the amount of free disk space */
				char*			drive,			/* in, The name of the drive to be checked for free disk space, i.e "A:" */
				XTVFSSpaceInfo*	diskInfo		/* out, free disk space information */
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_DetailedDiskFreeSpace(		/* Get detailed disk space status  */
				char*			drive,			/* in, The name of the drive to be checked for free disk space, i.e "A:" */
				XTVFSDetailedSpaceInfo*	diskInfo	/* out,Disk space information */
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_GetNumFilesystem(				/* Query the number of file systems on the disk */
				int*			num				/* out, the number of file systems on the disk, currently always 1 */
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_GetFileSystem(				/* Is not implemented */
				int					index,
				xtvfsFileSystem*	fs
				)
{
 return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_setReachedMinNotify(			/* Is not implemented */
				XI64*				minDiskSpace,
				XTVMinNotifyCB		pXTVMinNotify
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_ClaimDiskAccess(void)
{
 return XTVFS_ERROR;
}
		/* Requests exclusive access to a disk for a third party (i.e. record and play drivers or an additional file system on the same hard drive). */
XTVFSSTATUS XTVFS_ReleaseDiskAccess(void)
{
 return XTVFS_ERROR;
}
		/* Releases exclusive access to a disk. Should be called after XTVFS_ClaimDiskAccess */
XTVFSSTATUS XTVFS_Format(						/* Formats a given disk according to its size as a single partitioned disk */
				char *drive						/* The name of the drive to format. Currently only "A:" is supported */
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_GetLastError(void)
{
 return XTVFS_ERROR;
}
			 /* returnes last error for current task */
XTVFSSTATUS XTVFS_CreateTransaction(XTVFS_Trans *phandle)
{
 return XTVFS_ERROR;
}
	/* Is not implemented */
XTVFSSTATUS XTVFS_CloseTransaction(XTVFS_Trans handle)
{
 return XTVFS_ERROR;
}
		/* Is not implemented */

/* power state functions */

XTVFSSTATUS XTVFS_SetPowerState(					/* change power state */
				char			*driveName,		/* "a" */
				XTV_POWER_STATE powerState
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_GetPowerState(					/* power state query */
				char			*driveName,		/* "a" */
				XTV_POWER_STATE *powerState
				)
{
 return XTVFS_ERROR;
}

				/* ask XTVFS to call callback on every power state change */
XTVFSSTATUS XTVFS_AttachPowerObserver(XTVFS_POWER_STATE_CHANGED_NOTIFY callback)
{
 return XTVFS_ERROR;
}

				/* ask XTVFS which power states are supported */
XTVFSSTATUS XTVFS_GetAvailablePowerStates(
				char			*driveName,		/* "a" */
				int				*powerStates		/* out, ORed supported power states */
				)
{
 return XTVFS_ERROR;
}


				/* returns 1 if powerState enables IO operations, 0 otherwise */
int XTVFS_PowerReady(
				char			*driveName,		/* "a" */
				XTV_POWER_STATE powerState
				)
{
 return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_GetContiguousAllocatedBlocks(		/* inqire LBA of contiguous region of the file */
				xtvfsFile		handle,				/* in, The file handle */
				XI64*			offset,				/* in, region offset from the beginning of the file */
				XI64*			pnumbytes,			/* in/out, the number of required/available bytes */
				LBA*			lba,				/* out, LBA of requested region */
				XTVFSDMACB		pdmacompletecb		/* for future use, set it to -1 */
        )
{
 return XTVFS_ERROR;
}


XSTATUS XHddLowSetPowerState(int driveno, XTV_POWER_STATE powerState)
{
  return XSTATUS_ERROR;
}

XSTATUS XHddLowGetPowerState(int driveno, XTV_POWER_STATE *powerState)
{
  return XSTATUS_ERROR;
}

typedef void (*XHDD_LOW_POWER_STATE_CHANGED)(
			int				driveno,
			XTV_POWER_STATE powerState	/* new power state */
					);

XSTATUS XHddLowAttachPowerObserver(XHDD_LOW_POWER_STATE_CHANGED callback)
{
  return XSTATUS_ERROR;
}

XSTATUS XHddLowGetAvailablePowerStates(
			int				driveno,
			int				*powerState		/* out, ORed supported power states */
			)
{
  return XSTATUS_ERROR;
}
int XHddLowPowerReady(int driveno, XTV_POWER_STATE powerState)
{
  return XSTATUS_ERROR;
}

/* STUBS for XTV Media Access API's (Middleware wrapper interface)*/
XSTATUS  XTVMA_Init (void)
{
  return XTVFS_SUCCEED;
}

XSTATUS  XTVMA_CreateRec (char *recName)
{
  return XTVFS_SUCCEED;
}

XSTATUS  XTVMA_DeleteRec (char *recName)
{
  return XTVFS_SUCCEED;
}

XSTATUS  XTVMA_RenameRec (char *oldRecName, char *newRecName)
{
  return XTVFS_SUCCEED;
}

XSTATUS  XTVMA_IsRecExist (char *recName, int *recExist)
{
  return XTVFS_SUCCEED;
}

XSTATUS  XTVMA_GetRecSize (char *recName, XI64 *recSize)
{
  return XTVFS_SUCCEED;
}

XSTATUS  XTVMA_GetDrvRecID (char *recName, char *drvRecID)
{
  return XTVFS_SUCCEED;
}

XSTATUS  XTVMA_CutRec (char *recName, unsigned long timeOffset, enum XTVMA_OFFSET_ORIGIN origin,
						  unsigned long *actualTimeOffset)
{
  return XTVFS_SUCCEED;
}

XSTATUS  XTVMA_DivideRec (char *recName, unsigned long timeOffset, enum XTVMA_OFFSET_ORIGIN origin,
						  char *newRecName,unsigned long *actualTimeOffset)
{
  return XTVFS_SUCCEED;
}

XSTATUS  XTVMA_TruncateRec (char *recName, unsigned long timeOffset, unsigned long *actualTimeOffset)
{
  return XTVFS_SUCCEED;
}

XSTATUS  XTVMA_GetRecDuration (char *recName, unsigned long *recDuration)
{
  return XTVFS_SUCCEED;
}

XSTATUS  XTVMA_ResetRecTimeBase (char *recName)
{
  return XTVFS_SUCCEED;
}

XSTATUS  XTVMA_GetRecSafeTime (char *recName, unsigned long *recSafeTime)
{
  return XTVFS_SUCCEED;
}

XSTATUS  XTVMA_CreateTestRecordings (XULONG *num_records, XULONG *one_record_size, char *rec_name_prefix,
									XULONG fragmentation)
{
  return XTVFS_SUCCEED;
}
/* End of STUBS for XTV Media Access API's (Middleware wrapper interface)*/

typedef XULONG XCRIDRES_HANDLE;

PUBFUNC XSTATUS CRIDRES_CB_Initlized (_out_ XULONG *client_data_handle)
{
  return XSTATUS_ERROR;
}

PUBFUNC XSTATUS CRIDRES_CB_ResultAvailable (_in_ XULONG client_data_handle,_in_ XCRIDRES_HANDLE handle)
{
  return XSTATUS_ERROR;
}

}
#endif

