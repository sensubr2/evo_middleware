#if SQLITE_OS_POSIX
/* HDI include */
#include "type.h"
#include "xtvtypes.h"

/* API include */
#include "apitype.h"
#include "apicdb.h"
#include "apidbm.h"
#include "apisienq.h"
#include "api_cmm.h"

#include "sqlite3.h"
#include "os_stb.h"

#if defined(NDS_STB)
/* Intermodule includes */
#include "type.h"
#else
#define fread_unlocked fread
#define fwrite_unlocked fwrite
#endif

#if !defined(MAX_PATH)
#define MAX_PATH 255
#endif
#define FS_POSIX_SECTOR_SIZE (4*1024) /* 4K */
#define FS_FILENAME_OFFSET 6

#define FS_POSIX_NAME             "posix"
#define MAX_FILENAME_LENGTH 256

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
#define posixDlOpen  0
#define posixDlError 0
#define posixDlSym   0
#define posixDlClose 0

/*
** Flag for intialization. This is used to avoid multiple registeration of
** File system related methods
*/
static int sqlite3_posix_initlization = 0;

/*
** The posixFile structure is a subclass of sqlite3_file* specific to the POSIX
** portability layer.
*/
typedef struct posixFile posixFile;
struct posixFile
{
    const sqlite3_io_methods *pMethod;/* Must be first */
    HANDLE h;               /* Handle for accessing the file */
    unsigned char locktype; /* Type of lock currently held on this file */
    short sharedLockByte;   /* Randomly chosen byte used as a shared lock */
};


/*Local Functions*/
static int posixCurrentTime(sqlite3_vfs *pVfs, double *prNow);

/*****************************************************************************
** The next group of routines implement the I/O methods specified
** by the sqlite3_io_methods object.
******************************************************************************/


/*******************************************************************************
 *
 *  Function Name : posixClose
 *  Description   : close the file
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixClose(sqlite3_file *id)
{
    int rc = 0;
    posixFile *pFile = (posixFile*)id;

    rc = fclose(pFile->h);
    OpenCounter(-1);

    return rc ? SQLITE_OK : SQLITE_IOERR;
}

/*******************************************************************************
 *
 *  Function Name : posixRead
 *  Description   : Read data from a file into a buffer
 *                  Return SQLITE_OK if all bytes were read successfully and
 *                  SQLITE_IOERR if anything goes wrong
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixRead(
    sqlite3_file *id,          /* File to read from */
    void *pBuf,                /* Write content into this buffer */
    int amt,                   /* Number of bytes to read */
    sqlite3_int64 offset)      /* Begin reading at this offset */
{
    LONG lowerBits = offset & 0xffffffff;
    DWORD rc;
    DWORD got;
    posixFile *pFile = (posixFile*)id;

    assert( id!=0 );
    SimulateIOError(return SQLITE_IOERR_READ);

    rc = fseek(pFile->h, lowerBits, SEEK_SET);
    if( rc==INVALID_SET_FILE_POINTER)
    {
        return SQLITE_FULL;
    }
    while ((amt > 0) &&
           ((got = fread_unlocked(pBuf, 1, amt, pFile->h)) != 0) &&
           (got > 0))
    {
        amt -= got;
        pBuf = &((char*)pBuf)[got];
    }

    if ( amt > (int)got )
    {
        /* Unread parts of the buffer must be zero-filled */
        memset(&((char*)pBuf)[got], 0, amt-got);
        return SQLITE_IOERR_SHORT_READ;
    }

    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : posixWrite
 *  Description   : Write data from a buffer into a file.
 *                  Return SQLITE_OK on success or some other error code on failure.
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixWrite(
    sqlite3_file *id,         /* File to write into */
    const void *pBuf,         /* The bytes to be written */
    int amt,                  /* Number of bytes to write */
    sqlite3_int64 offset)     /* Offset into the file to begin writing at */
{
    LONG lowerBits = offset & 0xffffffff;
    DWORD rc;
    DWORD wrote;
    posixFile *pFile = (posixFile*)id;
    assert( id!=0 );
    SimulateIOError(return SQLITE_IOERR_WRITE);
    SimulateDiskfullError(return SQLITE_FULL);

    rc = fseek(pFile->h, lowerBits, SEEK_SET);
    if( rc==INVALID_SET_FILE_POINTER)
    {
        return SQLITE_FULL;
    }
    assert( amt>0 );
    while(
     (amt>0)
     && (wrote = fwrite_unlocked(pBuf, 1, amt, pFile->h))!=0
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
 *  Function Name : posixTruncate
 *  Description   : Truncate an open file to a specified size
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixTruncate(sqlite3_file *id, sqlite3_int64 nByte)
{
    SimulateIOError(return SQLITE_IOERR_TRUNCATE);
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : posixSync
 *  Description   : Make sure all writes to a particular file are committed to disk
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixSync(sqlite3_file *id, int flags)
{
    posixFile *pFile = (posixFile*)id;
#ifdef SQLITE_NO_SYNC
    return SQLITE_OK;
#else
    fsync(pFile->h);
    return SQLITE_OK;
#endif
}


/*******************************************************************************
 *
 *  Function Name : posixFileSize
 *  Description   : Determine the current size of a file in bytes
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixFileSize(sqlite3_file *id, sqlite3_int64 *pSize)
{
    posixFile *pFile = (posixFile*)id;
    DWORD curLoc;
    SimulateIOError(return SQLITE_IOERR_FSTAT);

    curLoc = ftell(pFile->h);
    fseek(pFile->h, 0, SEEK_END);
    *pSize = ftell(pFile->h);
    fseek(pFile->h, curLoc, SEEK_SET);
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : getReadLock
 *  Description   : Acquire a reader lock
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int getReadLock(posixFile *pFile)
{
    return SQLITE_OK;
}


/*******************************************************************************
 *
 *  Function Name : unlockReadLock
 *  Description   : Undo a readlock
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int unlockReadLock(posixFile *pFile)
{
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : posixLock
 *  Description   : Lock the file
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixLock(sqlite3_file *id, int locktype)
{
    return SQLITE_OK;
}


/*******************************************************************************
 *
 *  Function Name : posixCheckReservedLock
 *  Description   : This routine checks if there is a RESERVED lock held on the specified
 *                  file by this or any other process. If such a lock is held, return
 *                  non-zero, otherwise zero.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixCheckReservedLock(sqlite3_file *id, int *pResOut)
{
    *pResOut = 0;
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : posixUnlock1
 *  Description   : Lower the locking level on file descriptor id to locktype
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixUnlock1(sqlite3_file *id, int locktype)
{
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : posixFileControl
 *  Description   : Control and query of the open file handle.
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixFileControl(sqlite3_file *id, int op, void *pArg)
{
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : posixSectorSize
 *  Description   : Return the sector size in bytes
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixSectorSize(sqlite3_file *id)
{
    return FS_POSIX_SECTOR_SIZE;
}

/*******************************************************************************
 *
 *  Function Name : posixDeviceCharacteristics
 *  Description   : Return a vector of device characteristics
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixDeviceCharacteristics(sqlite3_file *id)
{
    return 0;
}

/*******************************************************************************
 *
 *  Function Name : posixDeviceCharacteristics
 *  Description   : This vector defines all the methods that can operate on
 *                  an sqlite3_file
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static const sqlite3_io_methods posixIoMethod =
{
  1,                        /* iVersion */
  posixClose,
  posixRead,
  posixWrite,
  posixTruncate,
  posixSync,
  posixFileSize,
  posixLock,
  posixUnlock1,
  posixCheckReservedLock,
  posixFileControl,
  posixSectorSize,
  posixDeviceCharacteristics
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
 *  Function Name : posixOpen1
 *  Description   : Open a file.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixOpen1(
    sqlite3_vfs *pVfs,        /* Not used */
    const char *zName,        /* Name of the file (UTF-8) */
    sqlite3_file *id,         /* Write the SQLite file handle here */
    int flags,                /* Open mode flags */
    int *pOutFlags)           /* Status return flags */
{
    HANDLE h;
    posixFile *pFile = (posixFile*)id;
    char filename[MAX_FILENAME_LENGTH] = {0};

    snprintf(filename, MAX_FILENAME_LENGTH, "%s", zName);

    if ( flags & SQLITE_OPEN_READWRITE )
    {
        /*
        ** Only file name is sent after removing file system indicator
        */
        h = (HANDLE)fopen((filename), "rb+");
    }

    if ( h == NULL )
    {
        if( flags & SQLITE_OPEN_CREATE )
        {
            /*
            ** Only file name is sent after removing file system indicator
            */
            h = (HANDLE)fopen(filename, "wb+");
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
        pFile->pMethod = &posixIoMethod;
        pFile->h = h;
        OpenCounter(+1);
        return SQLITE_OK;
    }
    else
    {
        *pOutFlags = 0;
        return SQLITE_CANTOPEN;
    }
}

/*******************************************************************************
 *
 *  Function Name : posixDelete
 *  Description   : Delete the named file.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixDelete(
    sqlite3_vfs *pVfs,          /* Not used on win32 */
    const char *zFilename,      /* Name of file to delete */
    int syncDir)                /* Not used on win32 */
{
    int rc;

    /*
    ** Only file name is sent after removing file system indicator
    */
    rc = remove(zFilename);
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : posixAccess
 *  Description   : Check the existance and status of a file.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixAccess(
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
 *  Function Name : posixFullPathname
 *  Description   : Turn a relative pathname into a full pathname.
 *                  Write the full pathname into zOut[].
 *                  zOut[] will be at least pVfs->mxPathname bytes in size.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixFullPathname(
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
 *  Function Name : posixRandomness
 *  Description   : Write up to nBuf bytes of randomness into zBuf.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixRandomness(sqlite3_vfs *pVfs, int nBuf, char *zBuf)
{
    int n = 0;
    UNUSED_PARAMETER(pVfs);
    n = nBuf;
    memset(zBuf, 0, nBuf);
    return n;
}


/*******************************************************************************
 *
 *  Function Name : posixSleep
 *  Description   : Sleep for a little while.  Return the amount of time slept.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixSleep(sqlite3_vfs *pVfs, int microsec)
{
  return SQLITE_OK;
}


/*******************************************************************************
 *
 *  Function Name : posixCurrentTime
 *  Description   : Find the current time (in Universal Coordinated Time).  Write the
 *                  current time and date as a Julian Day number into *prNow and
 *                  return 0.  Return 1 if the time and date cannot be found.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixCurrentTime(sqlite3_vfs *pVfs, double *prNow)
{
    *prNow = 0;
    return 0;
}

/*******************************************************************************
 *
 *  Function Name : posixGetLastError
 *  Description   : Get the last error
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int posixGetLastError(sqlite3_vfs *pVfs, int nBuf, char *zBuf)
{
    return getLastErrorMsg(nBuf, zBuf);
}


/*******************************************************************************
 *
 *  Function Name : sqlite3_os_posix_init
 *  Description   : Initialize the operating system interface.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
int sqlite3_os_posix_init(void)
{
    static sqlite3_vfs posixVfs = {
      1,                 /* iVersion */
      sizeof(posixFile),   /* szOsFile */
      MAX_PATH,          /* mxPathname */
      0,                 /* pNext */
      FS_POSIX_NAME,     /* zName */
      0,                 /* pAppData */

      posixOpen1,           /* xOpen */
      posixDelete,         /* xDelete */
      posixAccess,         /* xAccess */
      posixFullPathname,   /* xFullPathname */
      posixDlOpen,         /* xDlOpen */
      posixDlError,        /* xDlError */
      posixDlSym,          /* xDlSym */
      posixDlClose,        /* xDlClose */
      posixRandomness,     /* xRandomness */
      posixSleep,          /* xSleep */
      posixCurrentTime,    /* xCurrentTime */
      posixGetLastError    /* xGetLastError */
    };

    /* Register File system methods */
    sqlite3_vfs_register(&posixVfs, 0);

    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : sqlite3_os_posix_end
 *  Description   : Deinitialize the operating system interface.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
int sqlite3_os_posix_end(void)
{
    return SQLITE_OK;
}
#endif /* SQLITE_OS_POSIX */
