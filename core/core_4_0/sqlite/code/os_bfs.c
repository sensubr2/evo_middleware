/*
** 2004 May 22
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**    May you do good and not evil.
**    May you find forgiveness for yourself and forgive others.
**    May you share freely, never taking more than you give.
**
******************************************************************************
**
** This file contains code that is specific to NDS STB's.
**
*/

#if SQLITE_OS_BFS               /* This file is used for BFS file system */

/* General includes */
#include "os_common.h"

/* Intermodule includes */
#include "ucos.h"
#include "bfs.h"

/* Intramodule includes */
#include "sqliteInt.h"


#define MAX_PATH 255
#define FS_BFS_NAME             "bfs://"

typedef void* HANDLE;
typedef unsigned long DWORD;

/*
** Some compilers lack this definition.
*/

#ifndef INVALID_SET_FILE_POINTER
# define INVALID_SET_FILE_POINTER ((DWORD)-1)
#endif


/*
** Interfaces for opening a shared library, finding entry points
** within the shared library, and closing the shared library.
*/
#define bfsDlOpen  0
#define bfsDlError 0
#define bfsDlSym   0
#define bfsDlClose 0

/*
** Flag for intialization. This is used to avoid multiple registeration of 
** File system related methods 
*/
static int sqlite3_bfs_initlization = 0;

/*
** The bfsFile structure is a subclass of sqlite3_file* specific to the BFS
** portability layer.
*/
typedef struct bfsFile bfsFile;
struct bfsFile 
{
    const sqlite3_io_methods *pMethod;/* Must be first */
    HANDLE h;               /* Handle for accessing the file */
    unsigned char locktype; /* Type of lock currently held on this file */
    short sharedLockByte;   /* Randomly chosen byte used as a shared lock */
};


/*Local Functions*/
static int bfsCurrentTime(sqlite3_vfs *pVfs, double *prNow);

/*****************************************************************************
** The next group of routines implement the I/O methods specified
** by the sqlite3_io_methods object.
******************************************************************************/


/*******************************************************************************
 *
 *  Function Name : bfsClose
 *  Description   : close the file
 *
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsClose(sqlite3_file *id)
{
    int rc = 0;    
    bfsFile *pFile = (bfsFile*)id;
    
    rc = BFS_API_Close(pFile->h);
    OpenCounter(-1);
    
    return rc ? SQLITE_OK : SQLITE_IOERR;
}

/*******************************************************************************
 *
 *  Function Name : bfsRead
 *  Description   : Read data from a file into a buffer
 *                  Return SQLITE_OK if all bytes were read successfully and 
 *                  SQLITE_IOERR if anything goes wrong
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsRead(
    sqlite3_file *id,          /* File to read from */
    void *pBuf,                /* Write content into this buffer */
    int amt,                   /* Number of bytes to read */
    sqlite3_int64 offset)      /* Begin reading at this offset */
{
    LONG lowerBits = offset & 0xffffffff;
    DWORD rc;
    DWORD got;
    bfsFile *pFile = (bfsFile*)id;
    
    assert( id!=0 );
    SimulateIOError(return SQLITE_IOERR_READ);

    rc = BFS_API_Seek(pFile->h, lowerBits, SEEK_FROM_FILE_BEGIN);
    if( rc==INVALID_SET_FILE_POINTER)
    {
        return SQLITE_FULL;
    }

    got = BFS_API_Read(pBuf, amt, pFile->h);
    if( got==(DWORD)amt )
    {
        return SQLITE_OK;
    }else
    {
        /* Unread parts of the buffer must be zero-filled */
        memset(&((char*)pBuf)[got], 0, amt-got);
        return SQLITE_IOERR_SHORT_READ;
    }
}

/*******************************************************************************
 *
 *  Function Name : bfsWrite
 *  Description   : Write data from a buffer into a file.  
 *                  Return SQLITE_OK on success or some other error code on failure.
 *
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsWrite(
    sqlite3_file *id,         /* File to write into */
    const void *pBuf,         /* The bytes to be written */
    int amt,                  /* Number of bytes to write */
    sqlite3_int64 offset)     /* Offset into the file to begin writing at */
{
    LONG lowerBits = offset & 0xffffffff;
    DWORD rc;
    DWORD wrote;
    bfsFile *pFile = (bfsFile*)id;
    assert( id!=0 );
    SimulateIOError(return SQLITE_IOERR_WRITE);
    SimulateDiskfullError(return SQLITE_FULL);

    rc = BFS_API_Seek(pFile->h, lowerBits, SEEK_FROM_FILE_BEGIN);
    if( rc==INVALID_SET_FILE_POINTER)
    {
        return SQLITE_FULL;
    }
    assert( amt>0 );
    while(
     (amt>0)
     && (wrote = BFS_API_Write((UBYTE *)pBuf, amt, pFile->h))!=0
     && (wrote>0))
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
 *  Function Name : bfsTruncate
 *  Description   : Truncate an open file to a specified size
 *
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsTruncate(sqlite3_file *id, sqlite3_int64 nByte)
{
    SimulateIOError(return SQLITE_IOERR_TRUNCATE);
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : bfsSync
 *  Description   : Make sure all writes to a particular file are committed to disk
 *
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsSync(sqlite3_file *id, int flags)
{
#ifdef SQLITE_NO_SYNC
    return SQLITE_OK;
#else
    fsync(pFile->h);
    return SQLITE_OK;
#endif
}


/*******************************************************************************
 *
 *  Function Name : bfsFileSize
 *  Description   : Determine the current size of a file in bytes
 *
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsFileSize(sqlite3_file *id, sqlite3_int64 *pSize)
{
    bfsFile *pFile = (bfsFile*)id;
    DWORD curLoc;
    SimulateIOError(return SQLITE_IOERR_FSTAT);
    
    curLoc = BFS_API_Tell(pFile->h);
    BFS_API_Seek(pFile->h, 0, SEEK_FROM_FILE_END);
    *pSize = BFS_API_Tell(pFile->h);
    BFS_API_Seek(pFile->h, curLoc, SEEK_FROM_FILE_BEGIN);
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : bfsLock
 *  Description   : Lock the file
 *
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsLock(sqlite3_file *id, int locktype)
{
    return SQLITE_OK;
}


/*******************************************************************************
 *
 *  Function Name : bfsCheckReservedLock
 *  Description   : This routine checks if there is a RESERVED lock held on the specified
 *                  file by this or any other process. If such a lock is held, return
 *                  non-zero, otherwise zero.
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsCheckReservedLock(sqlite3_file *id, int *pResOut)
{
    *pResOut = 0;
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : bfsUnlock
 *  Description   : Lower the locking level on file descriptor id to locktype
 *
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsUnlock(sqlite3_file *id, int locktype)
{
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : bfsFileControl
 *  Description   : Control and query of the open file handle.
 *
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsFileControl(sqlite3_file *id, int op, void *pArg)
{
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : bfsSectorSize
 *  Description   : Return the sector size in bytes
 *
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsSectorSize(sqlite3_file *id)
{
    return BFS_SECTOR_SIZE_PARTITION_A;
}

/*******************************************************************************
 *
 *  Function Name : bfsDeviceCharacteristics
 *  Description   : Return a vector of device characteristics
 *
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsDeviceCharacteristics(sqlite3_file *id)
{
    return 0;
}

/*******************************************************************************
 *
 *  Function Name : bfsDeviceCharacteristics
 *  Description   : This vector defines all the methods that can operate on 
 *                  an sqlite3_file
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static const sqlite3_io_methods bfsIoMethod = 
{
  1,                        /* iVersion */
  bfsClose,
  bfsRead,
  bfsWrite,
  bfsTruncate,
  bfsSync,
  bfsFileSize,
  bfsLock,
  bfsUnlock,
  bfsCheckReservedLock,
  bfsFileControl,
  bfsSectorSize,
  bfsDeviceCharacteristics
};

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
 *  Function Name : bfsOpen
 *  Description   : Open a file.
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsOpen(
    sqlite3_vfs *pVfs,        /* Not used */
    const char *zName,        /* Name of the file (UTF-8) */
    sqlite3_file *id,         /* Write the SQLite file handle here */
    int flags,                /* Open mode flags */
    int *pOutFlags)           /* Status return flags */
{
    HANDLE h = NULL;
    bfsFile *pFile = (bfsFile*)id;

    if ( flags & SQLITE_OPEN_READWRITE )
    {
        /*
        ** Only file name is sent after removing file system indicator
        */
        h = (HANDLE)BFS_API_Open((zName), READWRITE_WRITE_FROM_EOF);
    }

    if ( h == NULL ) 
    {
        if( flags & SQLITE_OPEN_CREATE ) 
        {
            /*
            ** Only file name is sent after removing file system indicator
            */
            h = (HANDLE)BFS_API_Open(zName, READWRITE_WRITE_FROM_BEGINNING);
        }
    }

    if( pOutFlags )
    {
        if( flags & SQLITE_OPEN_READWRITE )
        {
            *pOutFlags = SQLITE_OPEN_READWRITE;
        }else
        {
            *pOutFlags = SQLITE_OPEN_READONLY;
        }
    }
    
    if (h != NULL) 
    {
        memset(pFile, 0, sizeof(*pFile));
        pFile->pMethod = &bfsIoMethod;
        pFile->h = h;
        OpenCounter(+1);
        return SQLITE_OK;
    } else 
    {
        if (pOutFlags != NULL)
        {
            *pOutFlags = 0;
        }
        return SQLITE_CANTOPEN;
    }
}

/*******************************************************************************
 *
 *  Function Name : bfsDelete
 *  Description   : Delete the named file.
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsDelete(
    sqlite3_vfs *pVfs,          /* Not used on win32 */
    const char *zFilename,      /* Name of file to delete */
    int syncDir)                /* Not used on win32 */
{
    int rc;

    /*
    ** Only file name is sent after removing file system indicator
    */
    rc = BFS_API_Delete((char *)zFilename);
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : bfsAccess
 *  Description   : Check the existance and status of a file.
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsAccess(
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
 *  Function Name : bfsFullPathname
 *  Description   : Turn a relative pathname into a full pathname.  
 *                  Write the full pathname into zOut[].  
 *                  zOut[] will be at least pVfs->mxPathname bytes in size.
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsFullPathname(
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
 *  Function Name : bfsRandomness
 *  Description   : Write up to nBuf bytes of randomness into zBuf.
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsRandomness(sqlite3_vfs *pVfs, int nBuf, char *zBuf)
{
    int n = 0;
    UNUSED_PARAMETER(pVfs);
    n = nBuf;
    memset(zBuf, 0, nBuf);
    return n;
}


/*******************************************************************************
 *
 *  Function Name : bfsSleep
 *  Description   : Sleep for a little while.  Return the amount of time slept.
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsSleep(sqlite3_vfs *pVfs, int microsec)
{
  return SQLITE_OK;
}


/*******************************************************************************
 *
 *  Function Name : bfsCurrentTime
 *  Description   : Find the current time (in Universal Coordinated Time).  Write the
 *                  current time and date as a Julian Day number into *prNow and
 *                  return 0.  Return 1 if the time and date cannot be found.
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsCurrentTime(sqlite3_vfs *pVfs, double *prNow)
{
    *prNow = 0;
    return 0;
}

/*******************************************************************************
 *
 *  Function Name : bfsGetLastError
 *  Description   : Get the last error
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int bfsGetLastError(sqlite3_vfs *pVfs, int nBuf, char *zBuf)
{
    return getLastErrorMsg(nBuf, zBuf);
}


/*******************************************************************************
 *
 *  Function Name : sqlite3_os_bfs_init
 *  Description   : Initialize the operating system interface.
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
int sqlite3_os_bfs_init(void)
{

    /* If BFS method registeration is done, then do registeration */
    if(!sqlite3_bfs_initlization)
    {
        static sqlite3_vfs bfsVfs = {
          1,                 /* iVersion */
          sizeof(bfsFile),   /* szOsFile */
          MAX_PATH,          /* mxPathname */
          0,                 /* pNext */
          FS_BFS_NAME,       /* zName */
          0,                 /* pAppData */
        
          bfsOpen,           /* xOpen */
          bfsDelete,         /* xDelete */
          bfsAccess,         /* xAccess */
          bfsFullPathname,   /* xFullPathname */
          bfsDlOpen,         /* xDlOpen */
          bfsDlError,        /* xDlError */
          bfsDlSym,          /* xDlSym */
          bfsDlClose,        /* xDlClose */
          bfsRandomness,     /* xRandomness */
          bfsSleep,          /* xSleep */
          bfsCurrentTime,    /* xCurrentTime */
          bfsGetLastError    /* xGetLastError */
        };

        /* Register File system methods */
        /* BFS is made as default file system to accomadate 
         * the clients who does not specify file system identifier as prefix 
         */
        sqlite3_vfs_register(&bfsVfs, 1);

        /* Initialization of BFS is done */
        sqlite3_bfs_initlization = 1;
    }
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : sqlite3_os_bfs_end
 *  Description   : Deinitialize the operating system interface.
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
int sqlite3_os_bfs_end(void)
{
    return SQLITE_OK;
}

#endif /* SQLITE_OS_BFS */

