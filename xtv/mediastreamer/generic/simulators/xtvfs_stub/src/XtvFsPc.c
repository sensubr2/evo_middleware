#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <stdint.h>

#ifdef STBS
#include <fcntl.h>
#else
#include <asm/fcntl.h>
#endif

//#include <direct.h>
#include <sys/types.h> 
#include <sys/stat.h> 
//#include "windows.h"
#include <unistd.h>
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xi64_conversion.h"
#include <string.h>

/* O.F.*/
//#include "Winbase.h"

#define NUM_CLUSTERS_FOR_SAFE_OFFSET 4U

void xtvfs_perror(const char *str);
static void ForwardSlashify(const char *infilename, char *outfilename);
 
static XTVFSSTATUS sError = 0;

void dir(char* root, char* PATTERN);


/*
void ParsePath(char* path, char* pdir, char* pfilename)
{
  char pFormatedPath[255];
  int backSlashFound;
  char* pTemp;
  int index;

  memset(pFormatedPath, 0, 255);
  
  backSlashFound = 0;
  pTemp = pFormatedPath;

  while (*path != 0) {
    if (*path  == '\\')
    {
      if (!backSlashFound)
      {
        backSlashFound = 1;
        *pTemp = '/';
        ++pTemp;
      }
    }
    else
    {
      backSlashFound = 0;
      *pTemp = *path;
      ++pTemp;
    }
    ++path;
  }
  *pTemp = 0;
  
  pTemp = rindex(pFormatedPath, '/');
  if (pTemp == NULL)
  {
    pdir[0] = 0;
    strcpy(pfilename, pFormatedPath);
  }
  else
  { 
    index = pTemp - pFormatedPath;
    strncpy(pdir, pFormatedPath, index);
    strcpy(pfilename, pFormatedPath+index+1);
  }
  //pdir[index] = 0;
}
*/

static void ForwardSlashify(const char *infilename, char *outfilename)
{    
    for (;*infilename; infilename++)
    {
	*outfilename = *infilename;
        if (*outfilename == '\\')
        {
            *outfilename = '/';
        }
	outfilename++;
    }
    *outfilename = 0;   
}


/*-----------------20/02/2000 1:54PM----------------
 * Files related API's
 * --------------------------------------------------*/
XTVFSSTATUS XTVFS_Open(char *path,xtvfsMode xmode, XI64* pfilesize,xtvfsFile *handle)
{
 // char* mode;
  mode_t mode = 0;
  char cwd[255];
  char relativewd[255];
  char actualName[255];
  char temp[120]; 
  
  sError = XTVFS_SUCCEED;

  memset(cwd, 0, 255);
  memset(relativewd, 0, 255);
  memset(actualName, 0, 255);
  
  /*
  ParsePath(filename, relativewd, actualName);
  */  
  ForwardSlashify(path, temp);
  
  if (xmode & XFS_MODE_TRUNCATE)
      mode |= O_TRUNC;

#ifndef STBS
  if (xmode & XFS_MODE_APPEND)
      mode |= O_APPEND;
#endif

  if (xmode & XFS_MODE_RDWR)
      mode |= O_RDWR;    
      
  if (xmode & XFS_MODE_CREATE)
      mode |= O_CREAT; 
  
  *handle = (xtvfsFile)open(temp, mode, S_IRUSR | S_IWUSR);
  if (*handle == -1)
  {
      xtvfs_perror("XTVFS_Open failed.\n");
      printf("file name: %s\n", temp);
      sError = XTVFS_ERROR;
  }
  else
  {
      printf("XTVFS_Open: opened file %s, handle = %d\n",
	     temp, *handle);
  }
  return sError;
}

/* implementation used only for getting sector size by FS Server */
XTVFSSTATUS XTVFS_RequiredAlignment(XULONG *pReqAlign, XULONG *pSectorSize)
{
    *pSectorSize = 512;
    *pReqAlign = 4095;
    return XTVFS_SUCCEED;
}

int XTVFS_Read(xtvfsFile handle,char *buffer,int numbytes)
{
    int bytes_read = read (handle, buffer, numbytes);
    if (bytes_read < numbytes)
    {
/*         bytes_read -= bytes_read % 4096; */
        sError = XTVFS_E_EOF;
    }

    return bytes_read;
}

XTVFSSTATUS XTVFS_ReadEx(xtvfsFile handle, char* buffer, int numbytes, int* pbytesRead)
{
    int bytes_read = read (handle, buffer, numbytes);
    if (bytes_read == -1)
    {
	*pbytesRead = 0;
	return XTVFS_ERROR;
    } 
    if (bytes_read < numbytes)
    {
	*pbytesRead = bytes_read;
	return XTVFS_E_EOF;
    }
    *pbytesRead = bytes_read;
    return XTVFS_SUCCEED;
}


int XTVFS_Write(xtvfsFile handle, const char *buffer, int numbytes, XTVFS_Trans trans_handle)
{
  //return fwrite(buffer, 1, (size_t)numbytes, (FILE*)handle);
    
    int i = write(handle, buffer, numbytes);
    if(i == -1)
    {
	xtvfs_perror("XTVFS_Write failed");	
    }
    return i;
}

XTVFSSTATUS XTVFS_WriteEx(xtvfsFile handle, const char *buffer, int numbytes, int* pbytesWritten)
{
  //return fwrite(buffer, 1, (size_t)numbytes, (FILE*)handle);
    
    int i = write(handle, buffer, numbytes);
    if(i == -1)
    {
	xtvfs_perror("XTVFS_WriteEx failed");
	*pbytesWritten = 0;
	return XTVFS_ERROR;
    }
    *pbytesWritten = i;
    return XTVFS_SUCCEED;
}


XTVFSSTATUS XTVFS_Seek(xtvfsFile handle, const XI64* pOffset64, XFS_SEEK_MODE origin, XI64* pNewOffset64)
{
  long high;
  unsigned long offset, newOffset;
  XI64 off;
  int whence;

  sError = XTVFS_SUCCEED;

  switch (origin)
  {
    case XFS_SEEK_MODE_SET:
      whence = SEEK_SET;
      break;
    case XFS_SEEK_MODE_CUR:
      whence = SEEK_CUR;
      break;
    case XFS_SEEK_MODE_END:
      whence = SEEK_END;
      break;
  }

  if(!pOffset64){
    pOffset64 = &off;
    XI64SetLong(&off, 0, 0);
  }
  
  XI64GetLong(pOffset64, &high, &offset);
  if ( (newOffset = lseek(handle, offset, whence)) < 0)
  {
    sError = XTVFS_ERROR;
  }

  /*if ( (newOffset = ftell((FILE*)handle)) == -1)
  sError = XTVFS_ERROR;*/

  XI64SetLong(pNewOffset64, high, newOffset);  
  return sError;
}

XTVFSSTATUS XTVFS_SetSize(xtvfsFile handle, const XI64* psize)
{   
    int res;
    sError = XTVFS_SUCCEED;
   
    res = ftruncate(handle, XI64Low(psize));
    if (res != 0) /* ftruncate 2nd param from signed int type */
    {
	xtvfs_perror("XTVFS_SetSize(): ftruncate failed");
	sError = XTVFS_ERROR;
    }

    return sError;
}

XTVFSSTATUS XTVFS_Close(xtvfsFile handle)
{
  sError = XTVFS_SUCCEED;
  //if (close((FILE*)handle) != 0)
  if (close(handle) != 0)
  {
    sError = XTVFS_ERROR;
    printf("XTVFS_Close: closed handle = %d\n", handle);
    xtvfs_perror("XTVFS_Close: failed");
  }
  else
  {
      printf("XTVFS_Close: closed handle = %d\n", handle);
  }

  return sError;
}

XTVFSSTATUS XTVFS_Flush(xtvfsFile handle)
{
  sError = XTVFS_SUCCEED;
  /*if (flush((FILE*)handle) != 0)
  sError = XTVFS_ERROR;*/
  return sError;
}

XTVFSSTATUS XTVFS_FileDivide(xtvfsFile handle, XULONG size, const char* newFileName)
{
  sError = XTVFS_ERROR;
  return sError;
}

XTVFSSTATUS XTVFS_Delete(const char *filename)
{
  char pRelativewd[255];
  char pActualName[255];
  char pCwd[255];
  
  sError = XTVFS_SUCCEED;

  memset(pCwd, 0, 255);
  memset(pRelativewd, 0, 255);
  memset(pActualName, 0, 255);
   
  /*
  ParsePath(filename, pRelativewd, pActualName);

  getcwd(pCwd, 255);
  chdir(pRelativewd);
  */

  if (unlink(filename) != 0)  {
    if (errno == ENOENT)
      sError = XTVFS_E_NOENT;
    else
      sError = XTVFS_ERROR;
  }
  /*
  chdir(pCwd);
  */
  return sError;
}

XTVFSSTATUS XTVFS_Rename(const char *oldFileName, const char *newFileName)
{
  sError = XTVFS_SUCCEED;
  if (rename(oldFileName, newFileName) != 0)
    sError = XTVFS_ERROR;
  return sError;
}

XTVFSSTATUS XTVFS_stat(char *path, XTVFSFileStatus *pinfo)
{
  struct stat buffer;
  char cwd[255];
  char relativewd[255];
  char actualName[255];
  char temp[120]; 

    
  ForwardSlashify(path, temp);
  
  sError = XTVFS_SUCCEED;

  memset(cwd, 0 ,255);
  memset(relativewd, 0, 255);
  memset(actualName, 0, 255);
  
  /*
  ParsePath(temp, relativewd, actualName);
  getcwd(cwd, 255);
  chdir(relativewd);
  */
  if (stat(temp, &buffer) != 0) 
  {
    xtvfs_perror("XTVFS_stat failed\n");
    sError = XTVFS_ERROR;
  }
  else
  {          
    /* pinfo->st_dev = buffer.st_dev; */        /* (drive number, xtvfs) */
    /* pinfo->st_ino = buffer.st_ino; */         /* inode number (0) */
    pinfo->st_mode  = buffer.st_mode;        /* (see S_xxxx below) */
    /* pinfo->st_nlink = buffer.st_nlink; */     /* (always 1) */
    pinfo->st_rdev  = buffer.st_rdev;        /* (drive number, rtfs) */
    XI64SetLong(&pinfo->st_size, 0L, buffer.st_size);        /* file size, in bytes */
//  pinfo->st_atime_ = buffer.st_atime;       /* last access (all times are the same) */
//  pinfo->st_mtime_ = buffer.st_mtime;       /* last modification */
//  pinfo->st_ctime_ = buffer.st_ctime;       /* last file status change */
    pinfo->st_blksize = 0x40000000;          /* big cluster size, so no calls to XTVFS_FileDivide above */
    pinfo->st_blocks = buffer.st_size/pinfo->st_blksize;      /* blocks allocated for file */
    pinfo->fattribute = 0; /* not implemented */    /* File attributes - DOS attributes (non standard */
  }
  
  /*
  chdir(cwd); 
  */
  return sError;
}

XTVFSSTATUS XTVFS_GetFreeContiguousBlocks ( xtvfsFile handle, XI64* pnumbytes,LBA *lba,XTVFSDMACB pdmacompletecb)
{
  sError = XTVFS_ERROR;
  return sError;
}

XTVFSSTATUS XTVFS_GetContiguousAllocatedBlocks (xtvfsFile handle, const XI64* offset,XI64* pnumbytes,LBA *lba,XTVFSDMACB pdmacompletecb)
{
  sError = XTVFS_ERROR;
  return sError;
}

/*-----------------20/02/2000 1:55PM----------------
 * Directory related API's
 * --------------------------------------------------*/
XTVFSSTATUS XTVFS_MkDir(const char *path)
{
  char temp[120];
  sError = XTVFS_SUCCEED;

  ForwardSlashify(path, temp);
  
  if (mkdir(temp, 0777) != 0)   
    sError = XTVFS_ERROR;
  return sError;
}

XTVFSSTATUS XTVFS_RmDir(const char *path)
{
  char temp[120];
  sError = XTVFS_SUCCEED;
  
  ForwardSlashify(path, temp);
  
  if (rmdir(temp) != 0)
    sError = XTVFS_ERROR;
  return sError;
}

XTVFSSTATUS XFS_IsDir(const char *path,Nboolean *b_dir)
{
    struct stat buffer;
    char temp[120];
    
    sError = XTVFS_SUCCEED;
  
    *b_dir = 0;   
    
    ForwardSlashify(path, temp);
    
    if (stat(temp, &buffer) != 0) 
    {
	if (errno == ENOENT)
	{
	    sError = XTVFS_E_NOENT;
	}
	else
	{
	    sError = XTVFS_ERROR;              
	}
	xtvfs_perror("XFS_IsDir() failed");
    }
    else
    {
        *b_dir = S_ISDIR(buffer.st_mode);
    }
    return sError;
}

XTVFSSTATUS XTVFS_setCWD(const char *path)
{
  char temp[120];
  sError = XTVFS_SUCCEED;

#ifndef STBS  
  ForwardSlashify(path, temp);
    
  if (chdir(temp) != 0)
    sError = XTVFS_ERROR;
#else
  sError = XTVFS_ERROR;
#endif

  return sError;
}

XTVFSSTATUS XTVFS_GFirst( xtvfsStatusObject *pstatobj,const char *pattern)
{
  return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_GNext(xtvfsStatusObject *pstatobj)
{
  return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_GDone(xtvfsStatusObject *pstatobj)
{
  return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_Enumerate(char *root_search,int match_flags,char *match_pattern,int maxdepth,XTVENUMCB pxtvenumcb)
{
  return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_getCWD(char *path)
{
  char temp[120];
  sError = XTVFS_SUCCEED;
#ifndef STBS
  ForwardSlashify(path, temp);
  
  if (getcwd(temp, 255) == NULL)
    sError = XTVFS_ERROR;
#else
  sError = XTVFS_ERROR;
#endif
  return sError;
}

/*-----------------20/02/2000 1:55PM----------------
 * General API's
 * --------------------------------------------------*/
XTVFSSTATUS XTVFS_GetNumFilesystem(int *num)
{
  return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_GetFileSystem(int index,xtvfsFileSystem *fs)
{
  return XTVFS_ERROR;
}

XTVFSSTATUS XTVFS_setReachedMinNotify(const XI64* minDiskSpace, XTVMinNotifyCB pXTVMinNotify)
{
	XTVFSSTATUS res = XTVFS_SUCCEED;
		printf ("\n XTVFS_setReachedMinNotify is not implemented");
	return res;
}

XTVFSSTATUS XTVFS_ClaimDiskAccess(void)
{
	XTVFSSTATUS res = XTVFS_SUCCEED;
		printf ("\n XTVFS_ClaimDiskAccess is not implemented");
	return res;
}

XTVFSSTATUS XTVFS_ReleaseDiskAccess(void)
{
	XTVFSSTATUS res = XTVFS_SUCCEED;
		printf ("\n XTVFS_ReleaseDiskAccess is not implemented");
	return res;
}

XTVFSSTATUS XTVFS_Format(const char *drive)
{
	XTVFSSTATUS res = XTVFS_SUCCEED;
		printf ("\n XTVFS_Format is not implemented");
	return res;
}

XTVFSSTATUS XTVFS_GetLastError()
{
  return sError;
}

XTVFSSTATUS XTVFS_Init(void)
{
    printf("* STUB * STUB * STUB *  Initializing XTVFS * STUB * STUB * STUB * STUB *\n");
  return 0;
}

XTVFSSTATUS XTVFS_DiskFreeSpace(const char* drive, XTVFSSpaceInfo *diskInfo )
{
  return XTVFS_ERROR;
}


XTVFSSTATUS XTVFS_GetSize(xtvfsFile	handle,	XI64*		psize)
{
	int result;
	struct stat status;
	result = fstat(handle, &status);
	if (result < 0)
		return XTVFS_ERROR;
	XI64SetLong(psize, 0, status.st_size);
	return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_SetMaxOffset (xtvfsFile handle, const XI64* maxOffset)
{
    XTVFSSTATUS status = XTVFS_SUCCEED;
    int         res = 0;
    xint64_t    posixMaxOffset;
	
    if (maxOffset == NULL) 
    {
	status = XTVFS_ERROR ; 
    } else
    {
	XI64_to_xint64_t(maxOffset, &posixMaxOffset) ;
	res = ftruncate64((int) handle, posixMaxOffset);
	if (res != 0 )
	{
	    status = XTVFS_ERROR ;
	}
	else
	{
	    status = XTVFS_SUCCEED;
	}
    }
    return status;
}

XTVFSSTATUS XTVFS_GetSafeOffset(char *filename, XI64* safeOffset)
{
    XTVFSSTATUS     status = XTVFS_SUCCEED;
    XTVFSFileStatus xtvfsFileStatus;
    XI64 s_numClustersForSafeOffset;

    XI64SetLong(&s_numClustersForSafeOffset, 0, NUM_CLUSTERS_FOR_SAFE_OFFSET);

     /* Check function parameters */
    if (safeOffset == NULL) {
        status = XTVFS_E_ARGUMENT;
    } else
    {
	status = XTVFS_stat(filename, &xtvfsFileStatus);
	if (status == XTVFS_SUCCEED)
	{
	    XI64SetLong(safeOffset, 0L, (unsigned long) xtvfsFileStatus.st_blksize);
	    XI64Mul(safeOffset, safeOffset, &s_numClustersForSafeOffset);

	    if ( XI64GE(safeOffset, &(xtvfsFileStatus.st_size)) )
	    {   /* The file's size is too small (it is NOT bigger than the safe offset). */
		status = XTVFS_E_BOF;           /* Meaning the file is too small */
	    } else 
	    {
		XI64Sub(safeOffset, &(xtvfsFileStatus.st_size), safeOffset);
	    }
	}
    }
    return status;
}




/* 
   perror is not alsway available (it is not in the posix subset and therefore not
   in available in STBS
*/

void xtvfs_perror(const char *str)
{
    printf("%s %s\n", str, strerror(errno));
}


void dir(char* root, char* PATTERN)
{
    printf("XTVFS STUB: dir() function not impleneted\n");
}
