/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EvoDB - PPVR
*  Task/Module Name    :  SqLite
*  File Name           :  os_xfs.c
*  Author              :  Shivesh G
*  Originated          :  23/07/2014 00:00:00
*
*  Description         :  This file contains the interface layer between SqLite
*                         and XTVFS (via SAM) [Currently defining for SAM
*                        (Storage access Manager)]
*
******************************************************************************/
#if SQLITE_OS_XFS

/*standard c includes*/
#include <stdio.h>
#include <string.h>

/* Intermodule includes */
#include "ucos.h"
#include "apitype.h"
#include "sam.h"

/* Intramodule includes */
#include "sqlite3.h"
#include "os_stb.h"

#define MAX_PATH 255
#define FS_XFS_NAME             "xfs://"

/*
** Some compilers lack this definition.
*/

#ifndef INVALID_SET_FILE_POINTER
# define INVALID_SET_FILE_POINTER ((long)-1)
#endif

#ifndef XFS_SECTOR_SIZE
  #ifdef FEATURE_4K_SECTOR_DRIVE
    #define XFS_SECTOR_SIZE (4096)
  #else
    #define XFS_SECTOR_SIZE (512)
  #endif
#endif

#define PADDING_BLOCK_SIZE  512

/* Same client ID as configured in sam.cfg for SQL client */
#define SAM_CLIENT_ID_SQL      16 //temp

#define LONG_BIT_MASK (0xFFFFFFFF)

/*
** Interfaces for opening a shared library, finding entry points
** within the shared library, and closing the shared library.
*/
#define xfsDlOpen  0
#define xfsDlError 0
#define xfsDlSym   0
#define xfsDlClose 0

/*
** Flag for intialization. This is used to avoid multiple registeration of
** File system related methods
*/
static int sqlite3_xfs_initlization = 0;
/*
** The xfsFile structure is a subclass of sqlite3_file* specific to the SAM (XTVFS)
** portability layer.
*/
typedef struct xfsFile
{
    const sqlite3_io_methods *pMethod;/* Must be first */
    LONG handle;               /* Handle for accessing the file */
    unsigned char locktype; /* Type of lock currently held on this file */
    short sharedLockByte;   /* Randomly chosen byte used as a shared lock */
}xfsFile;


/*
** Maximum supported path-length.
*/
#define MAX_XFS_PATHNAME 200
#define MAX_XFS_TMPFILE_NAME_ATTEMPTS 20

#ifndef ENABLE_SQLITE_STORAGE_IN_XTVFS
#define XFS_TMPFILE_RANDOMNUM_LENGTH 15
#else
#define XFS_TMPFILE_RANDOMNUM_LENGTH 5
#endif


#ifndef SQLITE_TEMP_FILE_PREFIX
#ifndef ENABLE_SQLITE_STORAGE_IN_XTVFS
# define SQLITE_TEMP_FILE_PREFIX "etilqs_"
#else
# define SQLITE_TEMP_FILE_PREFIX "e_"
#endif
#endif

int sqlite3_os_xfs_init(void);
int sqlite3_os_xfs_end(void);

/*Local Functions*/
static int UnixGetTempname(int nBuf, char *zBuf);
static BOOLEAN isFilePresent(char *name);

static int xfsCurrentTime(sqlite3_vfs *pVfs, double *prNow);

static int xfsFileSize(sqlite3_file *id, sqlite3_int64 *pSize);

static int xfsOpen(
    sqlite3_vfs *pVfs,        /* Not used */
    const char *zName,        /* Name of the file (UTF-8) */
    sqlite3_file *id,         /* Write the SQLite file handle here */
    int flags,                /* Open mode flags */
    int *pOutFlags);          /* Status return flags */

static int convertSAMtoSQLiteError(XLONG sam_status);

/*****************************************************************************
** The next group of routines implement the I/O methods specified
** by the sqlite3_io_methods object.
******************************************************************************/


/*******************************************************************************
 *
 *  Function Name : xfsClose
 *  Description   : close the file
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsClose(sqlite3_file *id)
{
    SAM_STATUS sam_status;
    xfsFile *pFile = (xfsFile*)id;

    sam_status = SAM_Close(SAM_CLIENT_ID_SQL, (XLONG)pFile->handle);
    OpenCounter(-1);

    return (sam_status == SAM_OK) ? SQLITE_OK : SQLITE_IOERR;
}

/*******************************************************************************
 *
 *  Function Name : xfsDelete
 *  Description   : Delete the named file.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsDelete(
    sqlite3_vfs *pVfs,          /* Not used on win32 */
    const char *zFilename,      /* Name of file to delete */
    int syncDir)                /* Not used on win32 */
{
    SAM_STATUS sam_status = SAM_ERROR;
    sam_status = SAM_Delete(SAM_CLIENT_ID_SQL, (XCHAR *)zFilename);
    /**/
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : xfsRead
 *  Description   : Read data from a file into a buffer
 *                  Return SQLITE_OK if all bytes were read successfully and
 *                  SQLITE_IOERR if anything goes wrong
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsRead(
    sqlite3_file *id,          /* File to read from */
    void *pBuf,                /* Write content into this buffer */
    int amt,                   /* Number of bytes to read */
    sqlite3_int64 offset)      /* Begin reading at this offset */
{
    xfsFile *pFile = (xfsFile*)id;
    STATUS ret_status = SQLITE_ERROR;
    SAM_STATUS sam_status;
    LONG bytes_read = 0;
    XI64 sam_offset = {{0,0}};
    XI64 new_offset = {{0,0}};

    assert( id!=0 );
    SimulateIOError(return SQLITE_IOERR_READ);

    sam_offset.DontUseIt[0] = offset & LONG_BIT_MASK;
    sam_offset.DontUseIt[1] = 0;

    sam_status = SAM_Seek(SAM_CLIENT_ID_SQL, pFile->handle, &sam_offset, SAM_SEEK_MODE_SET, &new_offset);

    sam_status |= SAM_Read(SAM_CLIENT_ID_SQL, pFile->handle,
                                (BYTE *)pBuf, (LONG)amt, &bytes_read);

    if(bytes_read ==(LONG)amt)
    {
        ret_status = SQLITE_OK;
    }
    else
    {
        /* Unread parts of the buffer must be zero-filled */
        memset(&((char*)pBuf)[bytes_read], 0, amt-bytes_read);
        ret_status = SQLITE_IOERR_SHORT_READ;
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : xfsTruncate
 *  Description   : Truncate an open file to a specified size
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsTruncate(sqlite3_file *id, sqlite3_int64 nByte)
{
    SimulateIOError(return SQLITE_IOERR_TRUNCATE);
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : xfsSync
 *  Description   : Make sure all writes to a particular file are committed to disk
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsSync(sqlite3_file *id, int flags)
{
    xfsFile *   pFile = (xfsFile*)id;

#ifdef SQLITE_NO_SYNC
    return SQLITE_OK;
#else
    SAM_Flush(SAM_CLIENT_ID_SQL, pFile->handle);
    return SQLITE_OK;
#endif
}


/*******************************************************************************
 *
 *  Function Name : xfsFileSize
 *  Description   : Determine the current size of a file in bytes
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsFileSize(sqlite3_file *id, sqlite3_int64 *pSize)
{
    xfsFile *   pFile = (xfsFile*)id;
    SAM_STATUS  sam_status = SAM_ERROR;
    XI64 sam_size = {{0,0}};

    SimulateIOError(return SQLITE_IOERR_FSTAT);

    if(pSize)
    {
        sam_status = SAM_GetSize(SAM_CLIENT_ID_SQL, pFile->handle, (XI64*)&sam_size);

        if(sam_status == SAM_OK)
        {
            *pSize = sam_size.DontUseIt[1];
            *pSize = *pSize << 32;
            *pSize |= sam_size.DontUseIt[0];
        }
    }
    return convertSAMtoSQLiteError(sam_status);
}

/*******************************************************************************
 *
 *  Function Name : xfsWrite
 *  Description   : Write data from a buffer into a file.
 *                  Return SQLITE_OK on success or some other error code on failure.
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsWrite(
    sqlite3_file *  id,         /* File to write into */
    const void *    pBuf,       /* The bytes to be written */
    int             amt,        /* Number of bytes to write */
    sqlite3_int64   offset)     /* Offset into the file to begin writing at */
{
    STATUS          status;
    SAM_STATUS      sam_status;
    LONG            lowerBits = offset & LONG_BIT_MASK;
    LONG            wrote;
    xfsFile *       pFile = (xfsFile*)id;
    UBYTE           padding[PADDING_BLOCK_SIZE];
    sqlite3_int64   pSize;
    ULONG           bytesToAllocate;
    unsigned int    bytesToWrite = PADDING_BLOCK_SIZE;
    XI64 sam_offset = {{0,0}};
    XI64 new_offset = {{0,0}};

    sam_offset.DontUseIt[0] = offset & LONG_BIT_MASK;
    sam_offset.DontUseIt[1] = 0;

    assert( id!=0 );
    SimulateIOError(return SQLITE_IOERR_WRITE);
    SimulateDiskfullError(return SQLITE_FULL);

    status = (int)xfsFileSize(id,&pSize);
    if(SQLITE_OK != status)
    {
        return status;
    }

    if(pSize < lowerBits)
    {
        sam_offset.DontUseIt[0] = 0;
        if (SAM_Seek(SAM_CLIENT_ID_SQL, (XLONG)pFile->handle, &sam_offset, SAM_SEEK_MODE_END, &new_offset) == SAM_OK)
        {
            memset(padding, 0, sizeof(padding));
            bytesToAllocate = lowerBits - pSize;

            /* allocate the missing bytes after EOF */
            while ((bytesToAllocate > 0) && (status == SAM_OK))
            {
                if (bytesToAllocate < PADDING_BLOCK_SIZE)
                {
                    bytesToWrite = bytesToAllocate;
                }
                status = SAM_Write(SAM_CLIENT_ID_SQL, (XLONG)pFile->handle,(XCHAR *)padding, (XLONG)bytesToWrite, (XLONG *)&wrote);
                bytesToAllocate -= bytesToWrite;
            }
        }
    }
    else
    {
        status = SAM_Seek(SAM_CLIENT_ID_SQL, (XLONG)pFile->handle, &sam_offset, SAM_SEEK_MODE_SET, &new_offset);
        if(status != SAM_OK && status != SAM_EOF)
        {
            return SQLITE_FULL;
        }
    }

    assert( amt>0 );

    while((amt>0)&&
          (sam_status = SAM_Write(SAM_CLIENT_ID_SQL, (XLONG)pFile->handle,(XCHAR *)pBuf, (XLONG)amt, (XLONG *)&wrote)) == SAM_OK &&
          (wrote>0))
    {
        amt -= wrote;
        pBuf = &((char*)pBuf)[wrote];
    }

    if( amt>(int)wrote )
    {
        return SQLITE_FULL;
    }

    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : xfsLock
 *  Description   : Lock the file
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsLock(sqlite3_file *id, int locktype)
{
    return SQLITE_OK;
}


/*******************************************************************************
 *
 *  Function Name : xfsCheckReservedLock
 *  Description   : This routine checks if there is a RESERVED lock held on the specified
 *                  file by this or any other process. If such a lock is held, return
 *                  non-zero, otherwise zero.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsCheckReservedLock(sqlite3_file *id, int *pResOut)
{
    *pResOut = 0;
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : xfsUnlock
 *  Description   : Lower the locking level on file descriptor id to locktype
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsUnlock(sqlite3_file *id, int locktype)
{
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : xfsFileControl
 *  Description   : Control and query of the open file handle.
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsFileControl(sqlite3_file *id, int op, void *pArg)
{
    return SQLITE_NOTFOUND;
}

/*******************************************************************************
 *
 *  Function Name : xfsSectorSize
 *  Description   : Return the sector size in bytes
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsSectorSize(sqlite3_file *id)
{
    return XFS_SECTOR_SIZE;
}

/*******************************************************************************
 *
 *  Function Name : xfsDeviceCharacteristics
 *  Description   : Return a vector of device characteristics
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsDeviceCharacteristics(sqlite3_file *id)
{
    return 0;
}

/*******************************************************************************
 *
 *  Function Name : xfsDeviceCharacteristics
 *  Description   : This vector defines all the methods that can operate on
 *                  an sqlite3_file
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static const sqlite3_io_methods xfsIoMethod =
{
  1,                        /* iVersion */
  xfsClose,
  xfsRead,
  xfsWrite,
  xfsTruncate,
  xfsSync,
  xfsFileSize,
  xfsLock,
  xfsUnlock,
  xfsCheckReservedLock,
  xfsFileControl,
  xfsSectorSize,
  xfsDeviceCharacteristics
};

/*******************************************************************************
 *
 *  Function Name : xfsOpen
 *  Description   : Open a file.
 *
 *  Parameters    : pVfs - file system: currently not used
 *                  zName - name of the to be opened
 *                  id - xfsFile information
 *                  flags - for creating file or read write
 *                  pOutFlags - returned based on file open
 *
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsOpen(
    sqlite3_vfs *pVfs,        /* Not used */
    const char *zName,        /* Name of the file (UTF-8) */
    sqlite3_file *id,         /* Write the SQLite file handle here */
    int flags,                /* Open mode flags */
    int *pOutFlags)           /* Status return flags */
{
    xfsFile *pFile = (xfsFile*)id;
    int sqlite_status = SQLITE_ERROR;;
    XLONG handle = SAM_INVALID_FILE_HANDLE;

    XI64 file_size = {{0,0}};

    int is_read_write = (flags & SQLITE_OPEN_READWRITE);
    int is_create = (flags & SQLITE_OPEN_CREATE);
    int is_delete = (flags & SQLITE_OPEN_DELETEONCLOSE);
    XLONG sam_flags = 0U, sam_flags_fallback = 0U;

    /* If argument zName is a NULL pointer, this function is required to open
    *  a temporary file. Use this buffer to store the file name in.
    */
    char zTmpname[MAX_XFS_PATHNAME+1]={0};

    if ( is_read_write )
    {
        sam_flags |= SAM_MODE_RDWR;
    }
    if ( is_create && zName)
    {
        sam_flags |= SAM_MODE_CREATE;
        sam_flags |= SAM_MODE_RDWR; /*make sure the file is writable and readable.*/
    }
    if(!zName && is_delete)
    {
        sam_flags |= SAM_MODE_TEMPORARY;
        sam_flags |= SAM_MODE_RDWR; /*make sure the file is writable and readable.*/
        sam_flags_fallback |= SAM_MODE_CREATE; /*if SAM_MODE_TEMPORATY fails, we need to create a temp file.*/
        sam_flags_fallback |= SAM_MODE_RDWR;
    }

    /*For a regular file, this open call is enough to either return a valid
     * file handle or give back an error.
     * Since 'SAM_MODE_TEMPORARY' needs linux kernel >= 3.11, this call will
     * fail when trying to create a temporary file on projects using
     * older linux kernel OR on projects using 'xtvfs' file system.
     */
    SAM_Open(SAM_CLIENT_ID_SQL,(XCHAR *)zName, sam_flags, &file_size, &handle);

    if(handle == SAM_INVALID_FILE_HANDLE && (sam_flags & SAM_MODE_TEMPORARY))
    {/*We either have an older kernel which does not support temp file creation
      * or 'xtvfs' file system is being used. So we need to create the temp file as
      * a regular file and take care of deleting it.*/

        /*Generate a temopary file name */
        sqlite_status = UnixGetTempname(MAX_XFS_PATHNAME+1, zTmpname);
        if( sqlite_status!=SQLITE_OK ){
          return sqlite_status;
        }
        zName = zTmpname;
        SAM_Open(SAM_CLIENT_ID_SQL,(XCHAR *)zName, sam_flags_fallback, &file_size, &handle);
    }

    if( pOutFlags )
    {
        if( flags & SQLITE_OPEN_READWRITE )
        {
            *pOutFlags = SQLITE_OPEN_READWRITE;
        }
        else
        {
            *pOutFlags = SQLITE_OPEN_READONLY;
        }
    }

    if (handle != SAM_INVALID_FILE_HANDLE)
    {
        memset(pFile, 0, sizeof(*pFile));
        pFile->pMethod = &xfsIoMethod;
        pFile->handle = handle;
        OpenCounter(+1);
        sqlite_status = SQLITE_OK;

        /*
         *If we have created the temp file as a regular file
         *we also need to delete it.
         *
         *The file can be used util SAM_Close() is called.
         *File system will delete the temp file after the file handle
         *is closed.
         */
        if((sam_flags & SAM_MODE_TEMPORARY) && zName){
            if(SAM_OK != SAM_Delete(SAM_CLIENT_ID_SQL,(XCHAR*)zName))
            {/*since here is a problem in delete, try to close the file*/
                sqlite_status = SQLITE_CANTOPEN;
                SAM_Close(SAM_CLIENT_ID_SQL,handle);
            }
        }
    } else
    {
 //       *pOutFlags = 0;
        sqlite_status = SQLITE_CANTOPEN;
    }

    return sqlite_status;
}

/*
** Create a temporary file name in zBuf.  zBuf must be allocated
** by the calling process and must be big enough to hold at least
** pVfs->mxPathname bytes.
*/
static int UnixGetTempname(int nBuf, char *zBuf)
{
    static const unsigned char zChars[] =
    "abcdefghijklmnopqrstuvwxyz"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "0123456789";
    unsigned int i = 0, j =0, attempts = 0;

    /* Check that the output buffer is large enough for the temporary file
     * name. If it is not, return SQLITE_ERROR.
     * +1 is for the null terminator.
    */
    if( (strlen(SQLITE_TEMP_FILE_PREFIX) + (XFS_TMPFILE_RANDOMNUM_LENGTH+1)) >= (size_t)nBuf )
    {
        return SQLITE_ERROR;
    }

    do{
        /*prefixing file name with a known constant name.Also making
         * sure that it does not use up the entire buffer, keeping
         * space for random string including the null terminator.*/
        sqlite3_snprintf(nBuf-(XFS_TMPFILE_RANDOMNUM_LENGTH+1), zBuf, SQLITE_TEMP_FILE_PREFIX);
        j = (int)strlen(zBuf);
        /*generating a XFS_TMPFILE_RANDOMNUM_LENGTH bytes long random number*/
        sqlite3_randomness(XFS_TMPFILE_RANDOMNUM_LENGTH, &zBuf[j]);
        for(i=0; i<XFS_TMPFILE_RANDOMNUM_LENGTH; i++, j++){
            zBuf[j] = (char)zChars[((unsigned char)zBuf[j])%(sizeof(zChars)-1)];
        }
        zBuf[j] = 0;
    }while(isFilePresent(zBuf) && (attempts++ < MAX_XFS_TMPFILE_NAME_ATTEMPTS));

    return (strlen(zBuf)?SQLITE_OK:SQLITE_ERROR);
}

/*if a file exists returns true and resets 'name' string to 0 length string.*/
static BOOLEAN isFilePresent(char *name)
{
    XI64 pfileSize = {{0,0}};
    XLONG sam_handle = 0U;
    SAM_STATUS status = SAM_OK;
    int ret_status = FALSE;

    status = SAM_Open(SAM_CLIENT_ID_SQL,(XCHAR *)name, SAM_MODE_RD_ONLY, &pfileSize, &sam_handle);
    if(SAM_OK == status)
    {
        ret_status = TRUE;
        SAM_Close(SAM_CLIENT_ID_SQL,sam_handle);
        name[0] = '\0';
    }
    else
    {
        ret_status = FALSE;
    }

    return ret_status;
}

/***************************************************************************
** Here ends the I/O methods that form the sqlite3_io_methods object.
**
** The next block of code implements the VFS methods.
****************************************************************************/

/*******************************************************************************
 *
 *  Function Name : getLastErrorMsg
 *  Description   : The return value of getLastErrorMsg is zero if the error
 *                  message fits in the buffer, or non-zero otherwise
 *                  (if the message was truncated).
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int getLastErrorMsg(int nBuf, char *zBuf)
{
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : xfsAccess
 *  Description   : Check the existance and status of a file.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsAccess(
    sqlite3_vfs *pVfs,         /* Not used on win32 */
    const char *zFilename,     /* Name of file to check */
    int flags,                 /* Type of test to make on this file */
    int *pResOut)              /* OUT: Result */
{
    *pResOut = 0;
    return SQLITE_OK;
}


/*******************************************************************************
 *
 *  Function Name : xfsFullPathname
 *  Description   : Turn a relative pathname into a full pathname.
 *                  Write the full pathname into zOut[].
 *                  zOut[] will be at least pVfs->mxPathname bytes in size.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsFullPathname(
    sqlite3_vfs *pVfs,            /* Pointer to vfs object */
    const char *zRelative,        /* Possibly relative input path */
    int nFull,                    /* Size of output buffer in bytes */
    char *zFull)                  /* Output buffer */
{
    int len;
    len = strlen(zRelative);

    if (len > nFull)
    {
        memcpy(zFull, zRelative, nFull);
        zFull[nFull] = '\0';
    }else
    {
        memcpy(zFull, zRelative, len);
        zFull[len] = '\0';
    }

    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : xfsRandomness
 *  Description   : Write up to nBuf bytes of randomness into zBuf.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsRandomness(sqlite3_vfs *pVfs, int nBuf, char *zBuf)
{
    int n = 0;
    UNUSED_PARAMETER(pVfs);
    n = nBuf;
    memset(zBuf, 0, nBuf);
    return n;
}


/*******************************************************************************
 *
 *  Function Name : xfsSleep
 *  Description   : Sleep for a little while.  Return the amount of time slept.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsSleep(sqlite3_vfs *pVfs, int microsec)
{
  return SQLITE_OK;
}


/*******************************************************************************
 *
 *  Function Name : xfsCurrentTime
 *  Description   : Find the current time (in Universal Coordinated Time).  Write the
 *                  current time and date as a Julian Day number into *prNow and
 *                  return 0.  Return 1 if the time and date cannot be found.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsCurrentTime(sqlite3_vfs *pVfs, double *prNow)
{
    *prNow = 0;
    return 0;
}

/*******************************************************************************
 *
 *  Function Name : xfsGetLastError
 *  Description   : Get the last error
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int xfsGetLastError(sqlite3_vfs *pVfs, int nBuf, char *zBuf)
{
    return getLastErrorMsg(nBuf, zBuf);
}

static int convertSAMtoSQLiteError(XLONG sam_status)
{
    int sqlite_status = SQLITE_ERROR;
    switch(sam_status)
    {
        case SAM_OK:
            sqlite_status = SQLITE_OK;
            break;

        case SAM_INVALID_MODE:
            sqlite_status = SQLITE_READONLY;
            break;

        case SAM_ERROR:
        default:
            sqlite_status = SQLITE_ERROR;
    }
    return sqlite_status;
}
/*******************************************************************************
 *
 *  Function Name : sqlite3_os_xfs_init
 *  Description   : Initialize the operating system interface.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 *****************************************************************************/
int sqlite3_os_xfs_init(void)
{
    /* If xfs method registeration is done, then do registeration */
    if(!sqlite3_xfs_initlization)
    {
        static sqlite3_vfs xfsVfs = {
          1,                 /* iVersion */
          sizeof(xfsFile),   /* szOsFile */
          MAX_PATH,          /* mxPathname */
          0,                 /* pNext */
          FS_XFS_NAME,       /* zName */
          0,                 /* pAppData */

          xfsOpen,           /* xOpen */
          xfsDelete,         /* xDelete */
          xfsAccess,         /* xAccess */
          xfsFullPathname,   /* xFullPathname */
          xfsDlOpen,         /* xDlOpen */
          xfsDlError,        /* xDlError */
          xfsDlSym,          /* xDlSym */
          xfsDlClose,        /* xDlClose */
          xfsRandomness,     /* xRandomness */
          xfsSleep,          /* xSleep */
          xfsCurrentTime,    /* xCurrentTime */
          xfsGetLastError    /* xGetLastError */
        };

        /* Register File system methods */
        sqlite3_vfs_register(&xfsVfs, 0);

        /* Initialization of xfs is done */
        sqlite3_xfs_initlization = 1;
    }
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : sqlite3_os_xfs_end
 *  Description   : Deinitialize the operating system interface.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
int sqlite3_os_xfs_end(void)
{
    return SQLITE_OK;
}
#endif /*SQLITE_OS_XFS*/

