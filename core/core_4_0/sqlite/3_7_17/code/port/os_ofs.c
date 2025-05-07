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
*  Project Name        :  MDM [Meta Data Manager]
*  Task/Module Name    :  SqLite
*  File Name           :  os_ofs.c
*  Author              :  Sairam G
*  Originated          :  01/01/2012 00:00:00
*
*  Description         :  This file contains the interface layer between SqLite
*                         and OFS [Currently defining for SAM
*                        (Storage access Manager)]
*
******************************************************************************/

#ifdef SQLITE_OS_OFS               /* This file is used for ofs file system */

/* Intermodule includes */
#include "ucos.h"
#include "apitype.h"
#include "apiofs.h"

/* Intramodule includes */
#include "sqliteInt.h"
#include "sqlite3.h"

/* General includes */
#include "os_common.h"

#define MAX_PATH 255
#define FS_OFS_NAME             "ofs://"

typedef unsigned long int DWORD;

/*
** Some compilers lack this definition.
*/

#ifndef INVALID_SET_FILE_POINTER
# define INVALID_SET_FILE_POINTER ((DWORD)-1)
#endif

#ifndef OFS_SECTOR_SIZE
#define OFS_SECTOR_SIZE (4*1024)
#endif

#define PADDING_BLOCK_SIZE 512



/*
** Interfaces for opening a shared library, finding entry points
** within the shared library, and closing the shared library.
*/
#define ofsDlOpen  0
#define ofsDlError 0
#define ofsDlSym   0
#define ofsDlClose 0

/*
** Flag for intialization. This is used to avoid multiple registeration of
** File system related methods
*/
static int sqlite3_ofs_initlization = 0;
/*
** The ofsFile structure is a subclass of sqlite3_file* specific to the ofs
** portability layer.
*/
typedef struct ofsFile
{
    const sqlite3_io_methods *pMethod;/* Must be first */
    OBJ_TAG tag;               /* Handle for accessing the file */
    unsigned char locktype; /* Type of lock currently held on this file */
    short sharedLockByte;   /* Randomly chosen byte used as a shared lock */
}ofsFile;


/*Local Functions*/
static int ofsCurrentTime(sqlite3_vfs *pVfs, double *prNow);

static int ofsFileSize(sqlite3_file *id, sqlite3_int64 *pSize);

static int ofsOpen(
    sqlite3_vfs *pVfs,        /* Not used */
    const char *zName,        /* Name of the file (UTF-8) */
    sqlite3_file *id,         /* Write the SQLite file handle here */
    int flags,                /* Open mode flags */
    int *pOutFlags);           /* Status return flags */

/*****************************************************************************
** The next group of routines implement the I/O methods specified
** by the sqlite3_io_methods object.
******************************************************************************/


/*******************************************************************************
 *
 *  Function Name : ofsClose
 *  Description   : close the file
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsClose(sqlite3_file *id)
{
    int rc = 0;
    ofsFile *pFile = (ofsFile*)id;

    rc = APIOfsObjectClose(pFile->tag);
    OpenCounter(-1);

    return rc ? SQLITE_OK : SQLITE_IOERR;
}

/*******************************************************************************
 *
 *  Function Name : ofsDelete
 *  Description   : Delete the named file.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsDelete(
    sqlite3_vfs *pVfs,          /* Not used on win32 */
    const char *zFilename,      /* Name of file to delete */
    int syncDir)                /* Not used on win32 */
{
    /* ULive02320301: Initiate the deletion of the file in SAM. If the file is present then SAM will delete the file
    and returns OK ,but if the file is not present then SAM returns SAM_ERROR instead of  SAM_NOENT currently.
    Since this needs to be corrected in SAM, as of now returning SQLITE_OK  irrespective of the status from SAM */

   APIOfsObjectRemove(zFilename);
   return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : ofsRead
 *  Description   : Read data from a file into a buffer
 *                  Return SQLITE_OK if all bytes were read successfully and
 *                  SQLITE_IOERR if anything goes wrong
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsRead(
    sqlite3_file *id,          /* File to read from */
    void *pBuf,                /* Write content into this buffer */
    int amt,                   /* Number of bytes to read */
    sqlite3_int64 offset)      /* Begin reading at this offset */
{
    DWORD rc = 1;
    DWORD got = 0;
    ofsFile *pFile = (ofsFile*)id;
    MW_LONG64 mw_offset;

    mw_offset.data[0] = offset& 0xffffffff;
    mw_offset.data[1] = 0;

    assert( id!=0 );
    SimulateIOError(return SQLITE_IOERR_READ);

    rc = APIOfsObjectSeek(pFile->tag, OFS_SEEK_SET, &mw_offset);
    if( rc==INVALID_SET_FILE_POINTER)
    {
        return SQLITE_FULL;
    }

    rc = APIOfsObjectReadData(pFile->tag, (UBYTE *)pBuf, amt, TRUE, &got);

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
 *  Function Name : ofsTruncate
 *  Description   : Truncate an open file to a specified size
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsTruncate(sqlite3_file *id, sqlite3_int64 nByte)
{
    SimulateIOError(return SQLITE_IOERR_TRUNCATE);
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : ofsSync
 *  Description   : Make sure all writes to a particular file are committed to disk
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsSync(sqlite3_file *id, int flags)
{
    ofsFile *   pFile = (ofsFile*)id;

#ifdef SQLITE_NO_SYNC
    return SQLITE_OK;
#else
    APIOfsObjectSync(pFile->tag);
    return SQLITE_OK;
#endif
}


/*******************************************************************************
 *
 *  Function Name : ofsFileSize
 *  Description   : Determine the current size of a file in bytes
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsFileSize(sqlite3_file *id, sqlite3_int64 *pSize)
{
    ofsFile *   pFile = (ofsFile*)id;
    MW_ULONG64  mw_offset;
    int         sqlite_status = SQLITE_OK;
    MW_ULONG64  mw_offset_set;
    int         rc;

    do
    {
        SimulateIOError(return SQLITE_IOERR_FSTAT);
        mw_offset.data[0] = 0;
        mw_offset.data[1] = 0;

        /* Get the current offset */
        rc = APIOfsObjectSeek(pFile->tag, OFS_SEEK_CURRENT, (MW_LONG64 *)&mw_offset);
        if( rc==INVALID_SET_FILE_POINTER)
        {
            sqlite_status = SQLITE_FULL;
            break;
        }

        mw_offset_set = mw_offset;

        mw_offset.data[0] = 0;
        mw_offset.data[1] = 0;
        /* Get the file size */
        rc = APIOfsObjectSeek(pFile->tag, OFS_SEEK_END, (MW_LONG64 *)&mw_offset);
        if( rc==INVALID_SET_FILE_POINTER)
        {
            sqlite_status = SQLITE_FULL;
            break;
        }

        *pSize = mw_offset.data[0];

        //mw_offset_set = mw_offset;
        /* Rset the offset to the original */
        rc = APIOfsObjectSeek(pFile->tag, OFS_SEEK_SET, (MW_LONG64 *)&mw_offset_set);
        if( rc==INVALID_SET_FILE_POINTER)
        {
            sqlite_status = SQLITE_FULL;
            break;
        }
    } while(0);

    return sqlite_status;
}

/*******************************************************************************
 *
 *  Function Name : ofsWrite
 *  Description   : Write data from a buffer into a file.
 *                  Return SQLITE_OK on success or some other error code on failure.
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsWrite(
    sqlite3_file *  id,         /* File to write into */
    const void *    pBuf,       /* The bytes to be written */
    int             amt,        /* Number of bytes to write */
    sqlite3_int64   offset)     /* Offset into the file to begin writing at */
{
    STATUS          status;
    LONG            lowerBits = offset & 0xffffffff;
    DWORD           rc;
    DWORD           wrote;
    ofsFile *       pFile = (ofsFile*)id;
    MW_LONG64       mw_offset;
    UBYTE           padding[PADDING_BLOCK_SIZE];
    sqlite3_int64   pSize;
    ULONG           bytesToAllocate;
    unsigned int    bytesToWrite = PADDING_BLOCK_SIZE;

    mw_offset.data[0] = offset& 0xffffffff;
    mw_offset.data[1] = 0;

    assert( id!=0 );
    SimulateIOError(return SQLITE_IOERR_WRITE);
    SimulateDiskfullError(return SQLITE_FULL);

    status = (int)ofsFileSize(id,&pSize);
    if(SQLITE_OK != status)
    {
        return status;
    }

    if(pSize < lowerBits)
    {
        mw_offset.data[0] = 0;
        if (APIOfsObjectSeek(pFile->tag, OFS_SEEK_END, &mw_offset) == OK)
        {
            memset(padding, 0, sizeof(padding));
            bytesToAllocate = lowerBits - pSize;

            /* allocate the missing bytes after EOF */
            while ((bytesToAllocate > 0) && (status == OK))
            {
                if (bytesToAllocate < PADDING_BLOCK_SIZE)
                {
                    bytesToWrite = bytesToAllocate;
                }
                status = APIOfsObjectWriteData(
                                            pFile->tag,
                                            (UBYTE *)padding,
                                            bytesToWrite,
                                            TRUE,
                                            &wrote);

                bytesToAllocate -= bytesToWrite;
            }
        }
    }
    else
    {
        status = APIOfsObjectSeek(pFile->tag, OFS_SEEK_SET, &mw_offset);
        if(status != OK && status != ERR_OFS_END_OF_FILE)
        {
            return SQLITE_FULL;
        }
    }

    assert( amt>0 );
    while(
     (amt>0)
     && ((rc = APIOfsObjectWriteData(pFile->tag, (UBYTE *)pBuf, amt, TRUE, &wrote))!=0)
     && (wrote>0))
    {
        amt -= wrote;
        pBuf = &((char*)pBuf)[wrote];
    }

    if( amt > (int)wrote )
    {
        return SQLITE_FULL;
    }

    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : ofsLock
 *  Description   : Lock the file
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsLock(sqlite3_file *id, int locktype)
{
    return SQLITE_OK;
}


/*******************************************************************************
 *
 *  Function Name : ofsCheckReservedLock
 *  Description   : This routine checks if there is a RESERVED lock held on the specified
 *                  file by this or any other process. If such a lock is held, return
 *                  non-zero, otherwise zero.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsCheckReservedLock(sqlite3_file *id, int *pResOut)
{
    *pResOut = 0;
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : ofsUnlock
 *  Description   : Lower the locking level on file descriptor id to locktype
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsUnlock(sqlite3_file *id, int locktype)
{
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : ofsFileControl
 *  Description   : Control and query of the open file handle.
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsFileControl(sqlite3_file *id, int op, void *pArg)
{
    /* ULive02312355: When App returns "SQLITE_NOTFOUND" for this API, SqLite will internally consider
       its implementation for the same */
    return SQLITE_NOTFOUND;
}

/*******************************************************************************
 *
 *  Function Name : ofsSectorSize
 *  Description   : Return the sector size in bytes
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsSectorSize(sqlite3_file *id)
{
    return OFS_SECTOR_SIZE;
}

/*******************************************************************************
 *
 *  Function Name : ofsDeviceCharacteristics
 *  Description   : Return a vector of device characteristics
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsDeviceCharacteristics(sqlite3_file *id)
{
    return 0;
}

/*******************************************************************************
 *
 *  Function Name : ofsDeviceCharacteristics
 *  Description   : This vector defines all the methods that can operate on
 *                  an sqlite3_file
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static const sqlite3_io_methods ofsIoMethod =
{
  1,                        /* iVersion */
  ofsClose,
  ofsRead,
  ofsWrite,
  ofsTruncate,
  ofsSync,
  ofsFileSize,
  ofsLock,
  ofsUnlock,
  ofsCheckReservedLock,
  ofsFileControl,
  ofsSectorSize,
  ofsDeviceCharacteristics
};

/*******************************************************************************
 *
 *  Function Name : ofsOpen
 *  Description   : Open a file.
 *
 *  Parameters    : pVfs - file system: currently not used
 *                  zName - name of the to be opened
 *                  id - ofsFile information
 *                  flags - for creating file or read write
 *                  pOutFlags - returned based on file open
 *
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsOpen(
    sqlite3_vfs *pVfs,        /* Not used */
    const char *zName,        /* Name of the file (UTF-8) */
    sqlite3_file *id,         /* Write the SQLite file handle here */
    int flags,                /* Open mode flags */
    int *pOutFlags)           /* Status return flags */
{
    OBJ_TAG tag = 0; /* initialise tag to default value */
    ofsFile *pFile = (ofsFile*)id;
    unsigned long int size = 0; /* It's dummy */
    STATUS ret_status;

    if ( flags & SQLITE_OPEN_READWRITE )
    {
        /*
        ** Only file name is sent after removing file system indicator
        */
        ret_status = APIOfsObjectOpen((const UBYTE *)zName, (UBYTE *)"r+", size, &tag);
    }

    if ( tag == (OBJ_TAG)NULL )
    {
        if( flags & SQLITE_OPEN_CREATE )
        {
            /*
            ** Only file name is sent after removing file system indicator
            */
            ret_status = APIOfsObjectOpen((const UBYTE *)zName, (UBYTE *)"w+", size, &tag);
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

    if (tag != (OBJ_TAG)NULL)
    {
        memset(pFile, 0, sizeof(*pFile));
        pFile->pMethod = &ofsIoMethod;
        pFile->tag = tag;
        OpenCounter(+1);
        return SQLITE_OK;
    } else
    {
 //       *pOutFlags = 0;
        return SQLITE_CANTOPEN;
    }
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
 *  Function Name : ofsAccess
 *  Description   : Check the existance and status of a file.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsAccess(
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
 *  Function Name : ofsFullPathname
 *  Description   : Turn a relative pathname into a full pathname.
 *                  Write the full pathname into zOut[].
 *                  zOut[] will be at least pVfs->mxPathname bytes in size.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsFullPathname(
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
 *  Function Name : ofsRandomness
 *  Description   : Write up to nBuf bytes of randomness into zBuf.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsRandomness(sqlite3_vfs *pVfs, int nBuf, char *zBuf)
{
    int n = 0;
    UNUSED_PARAMETER(pVfs);
    n = nBuf;
    memset(zBuf, 0, nBuf);
    return n;
}


/*******************************************************************************
 *
 *  Function Name : ofsSleep
 *  Description   : Sleep for a little while.  Return the amount of time slept.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsSleep(sqlite3_vfs *pVfs, int microsec)
{
  return SQLITE_OK;
}


/*******************************************************************************
 *
 *  Function Name : ofsCurrentTime
 *  Description   : Find the current time (in Universal Coordinated Time).  Write the
 *                  current time and date as a Julian Day number into *prNow and
 *                  return 0.  Return 1 if the time and date cannot be found.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsCurrentTime(sqlite3_vfs *pVfs, double *prNow)
{
    *prNow = 0;
    return 0;
}

/*******************************************************************************
 *
 *  Function Name : ofsGetLastError
 *  Description   : Get the last error
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static int ofsGetLastError(sqlite3_vfs *pVfs, int nBuf, char *zBuf)
{
    return getLastErrorMsg(nBuf, zBuf);
}


/*******************************************************************************
 *
 *  Function Name : sqlite3_os_ofs_init
 *  Description   : Initialize the operating system interface.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
int sqlite3_os_ofs_init(void)
{

    /* If ofs method registeration is done, then do registeration */
    if(!sqlite3_ofs_initlization)
    {
        static sqlite3_vfs ofsVfs = {
          3,                 /* iVersion */
          sizeof(ofsFile),   /* szOsFile */
          MAX_PATH,          /* mxPathname */
          0,                 /* pNext */
          FS_OFS_NAME,       /* zName */
          0,                 /* pAppData */

          ofsOpen,           /* xOpen */
          ofsDelete,         /* xDelete */
          ofsAccess,         /* xAccess */
          ofsFullPathname,   /* xFullPathname */
          ofsDlOpen,         /* xDlOpen */
          ofsDlError,        /* xDlError */
          ofsDlSym,          /* xDlSym */
          ofsDlClose,        /* xDlClose */
          ofsRandomness,     /* xRandomness */
          ofsSleep,          /* xSleep */
          ofsCurrentTime,    /* xCurrentTime */
          ofsGetLastError    /* xGetLastError */
        };

        /* Register File system methods */
        sqlite3_vfs_register(&ofsVfs, 0);

        /* Initialization of ofs is done */
        sqlite3_ofs_initlization = 1;
    }
    return SQLITE_OK;
}

/*******************************************************************************
 *
 *  Function Name : sqlite3_os_ofs_end
 *  Description   : Deinitialize the operating system interface.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
int sqlite3_os_ofs_end(void)
{
    return SQLITE_OK;
}

#endif
