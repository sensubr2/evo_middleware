// XExpPcXTVFS.cpp: implementation of the XExpPcXTVFS class.
//
//////////////////////////////////////////////////////////////////////

//#include "stdafx.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h> 
#include <malloc.h>
#include "XTVFSAPI.h"
#include "..\INC\XExpPcXTVFS.h"
#include "..\INC\XtvHD.h"
//#include "transfer.h"


#define XTVFS_FILE_TYPE_NONE         0
#define XTVFS_FILE_TYPE_DATA_WRITE   1
#define XTVFS_FILE_TYPE_DATA_READ    2
#define XTVFS_FILE_TYPE_STREAM_READ  3
#define XTVFS_FILE_TYPE_STREAM_WRITE 4




extern "C"
{
    void SetDriveNumber(int driveNumber);
}

//extern void SetDriveNumber(int driveNumber);

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

XExpPcXTVFS::XExpPcXTVFS()
{
    m_isXtvFsPCInitialized = false;
    m_FileType   = XTVFS_FILE_TYPE_NONE;
    m_isFileOpen = false;
    m_CopyBufferCounter = 0;
    m_CopyBufferLength  = 0;

    XI64SetLong(&m_LowBuffer_Size,0,LOW_BUFFER_SIZE); /*2 clusers ~3MB) */
    m_LowBuffer_RemainCounter  = 0;
    m_LowBuffer_lba      = -1;
}

XExpPcXTVFS::~XExpPcXTVFS()
{

}


// Initialization functions
int XExpPcXTVFS::FSOpenConnection(void* param)
{
	int i=0;
	int iCount = 0;
	XTVFSSTATUS fs;

	int DriveNum = 1;

	if (!m_isXtvFsPCInitialized)
	{
		DriveNum = (int)param;
        
        if (DriveNum == 0)
        {
            // Error - DriveNum can't be Zero. 
            /* 0 is normally the System HDD of the PC, 
               To prevent irreversible damage to the PC, we prevent to set Zero as XTVFS Drive
            */
            return XEXP_ERROR;
        }

        // Walk Around - must call before calling XTVFS_Init()
		// set "Physical Drive Number" direct to FS Driver (XT-T064), and bypass the XTVFS (XT-T042)
		SetDriveNumber(DriveNum);

		fs=XTVFS_Init();
		if(fs!=XTVFS_SUCCEED)
		{
			m_isXtvFsPCInitialized=false;
			return XEXP_ERROR;
		}
		else
		{
			m_isXtvFsPCInitialized=true;
		}

		// set Drive logical name
		sprintf(&m_logicalDrivesName[0][0],"A:\\");

		// set number of logical drives
		m_logicalDrivesCount = 1;
	}
	return XEXP_OK;
}

int XExpPcXTVFS::FSClose()
{
	// TODO: Close the XTVFS and set m_isXtvFsPCInitialized to FALSE
	return 0;
}


// Tree exploration functions
int XExpPcXTVFS::GetFirst(const char* Path,xFileInfo* fileInfo)
{
	XTVFSSTATUS fs;
    char path[XTVFS_MAX_PATH];
    xtvfsStatusObject *pXtvfxStatObj = (xtvfsStatusObject*) new xtvfsStatusObject;
	char              *WorkingPath    = (char*)malloc(XTVFS_MAX_PATH);

	// extract the "const" from buffer
	strncpy(path,Path,XTVFS_MAX_PATH);

	fs=XTVFS_GFirst(pXtvfxStatObj,path);
	if(fs!=XTVFS_SUCCEED)
    {
		return XEXP_ERROR;
    }
	else
    {
        _snprintf(WorkingPath,(strlen(Path)-3),Path); // remove the *.*
        WorkingPath[strlen(Path)-3] = 0; // add null terminator
        fileInfo->pContext = (void*)pXtvfxStatObj;
        fileInfo->pData    = (void*)WorkingPath;
		return XEXP_OK;
    }   
}

/*
Return:
  Nonzero if there are more files;
  Zero if this is the last file, (and the previous call to GetNextFile return Nonzero) 
*/
int XExpPcXTVFS::GetNextFile(xFileInfo* fileInfo)
{
	XTVFSSTATUS fs;
	Nboolean b_dir;
	int ret = 0;
	char fullPath[300];

    xtvfsStatusObject *pXtvfxStatObj = (xtvfsStatusObject*) fileInfo->pContext;
	char              *WorkingPath   = (char*)fileInfo->pData;

	//build full path (path+filename)
	sprintf(fullPath,"%s%s",WorkingPath,pXtvfxStatObj->filename);

	// Set the file name
	strncpy(fileInfo->szFileName,pXtvfxStatObj->filename,15);
	
  	// Set type
	if(pXtvfxStatObj->filename[0] == '.')
	{
		if(pXtvfxStatObj->filename[1] == '.')
		{
			fileInfo->xfType = XF_TYPE_DOTS; // is double dots
		}
		else
		{	
			fileInfo->xfType = XF_TYPE_NONE;  // is NOT TO DISPLAY
		}
	}
	else // is file or folder
	{
		// check if this is dir or file
		fs=XFS_IsDir(fullPath,&b_dir);
		if(fs!=XTVFS_SUCCEED)
			return 0;
		if(b_dir)
			fileInfo->xfType = XF_TYPE_FOLDER;    // is directory
		else 
			fileInfo->xfType = XF_TYPE_FILE;      // is file
	}

	// Set file status
	// TODO: ask Windows for the file status
	fileInfo->xfStatus = XF_STATUS_CLOSE;
	
    
    // Get the next file (or Error it was the last one)
	fs=XTVFS_GNext(pXtvfxStatObj);
	if(fs==XTVFS_SUCCEED)
		ret = 1;
	else
		ret = 0;

    return ret;
}


int XExpPcXTVFS::GetDone(xFileInfo* fileInfo)
{
	XTVFS_GDone((xtvfsStatusObject*) fileInfo->pContext);
    
    /* free resources */

    // free context
    if (fileInfo->pContext != 0)
        delete fileInfo->pContext;

    // free Data
    if (fileInfo->pData != 0)
        free(fileInfo->pData);

	return XEXP_OK;
}

// File status
int XExpPcXTVFS::GetFileInfo(const char* Path, xFileInfo* pFileInfo)
{
	XTVFSFileStatus  info;
	char searchPath[300];


	// copy to internal buffer
	strncpy(searchPath,Path,300);
	
	// Find the file size
	XTVFS_stat(searchPath,&info);
				
	// Set File Size
	XI64GetLong(&info.st_size,(long*)&(pFileInfo->fsHigh),&(pFileInfo->fsLow));

    //Set file type
    if ((info.st_mode & S_IFDIR) == S_IFDIR)
    	pFileInfo->xfType = XF_TYPE_FOLDER;
    else
        pFileInfo->xfType = XF_TYPE_FILE; 

	// TODO: Set file name
	pFileInfo->szFileName[0] = '\n';

	// TODO: ask Windows for the file status
	pFileInfo->xfStatus = XF_STATUS_CLOSE;

	return XEXP_OK;
}

/*******************************************************************************/
// file menipulation
/*******************************************************************************/

/* Open file for writing (stream or data)
   Always create new file, delete old file

   Return file handle, or zero if fail
*/
int XExpPcXTVFS::Create(const char* Path, int type, void** handle)
{
    XTVFSSTATUS		stat = XTVFS_SUCCEED;
    xtvfsMode       mode = 0;
    bool str = 0;
    char FileName[XTVFS_MAX_PATH];

    strncpy(FileName,Path,XTVFS_MAX_PATH);

    str |=  !(strcmp(&Path[strlen(Path)-4],".STR"));
    str |=  !(strcmp(&Path[strlen(Path)-4],".str"));

    if (str)
    {
        m_FileType =  XTVFS_FILE_TYPE_STREAM_WRITE;
        mode = XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE+XFS_MODE_READ + XFS_MODE_TRUNCATE + XFS_MODE_VFS ;
    }
    else
    {
        m_FileType =  XTVFS_FILE_TYPE_DATA_WRITE;
        mode = XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE+XFS_MODE_READ + XFS_MODE_TRUNCATE;
    }
   
    // open file on target size
	stat = XTVFS_Open(FileName,mode,0,(xtvfsFile*)handle);
	if(stat != XTVFS_SUCCEED)
		return XEXP_ERROR;

    m_isFileOpen = true;
    m_CopyBufferCounter = 0;
    m_CopyBufferLength = IO_BUFFER_SIZE;
    m_LowBuffer_RemainCounter  = 0;
    XI64SetLong(&m_LowBuffer_Size,0,LOW_BUFFER_SIZE);


	return XEXP_OK;
}


/* Open Existing file for reading */
int XExpPcXTVFS::Open(const char* Path, int type, void** handle)
{
    XTVFSSTATUS		stat = XTVFS_SUCCEED;
    xtvfsMode       mode = 0;
	XI64            xiSize;
    bool			str = 0;
    char			FileName[XTVFS_MAX_PATH];

    strncpy(FileName,Path,XTVFS_MAX_PATH);

    str |=  !(strcmp(&Path[strlen(Path)-4],".STR"));
    str |=  !(strcmp(&Path[strlen(Path)-4],".str"));

    if (str)
    {
        m_FileType =  XTVFS_FILE_TYPE_STREAM_READ;
        mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;
    }
    else
    {
        m_FileType =  XTVFS_FILE_TYPE_DATA_READ;
        mode = XFS_MODE_READ + XFS_MODE_RD_ONLY;
    }
   
    // open file on target size
	stat = XTVFS_Open(FileName,mode,0,(xtvfsFile*)handle);
	if(stat != XTVFS_SUCCEED)
		return XEXP_ERROR;

    m_isFileOpen = true;
    m_CopyBufferCounter = 0;
    m_CopyBufferLength = 0;
    XI64SetLong(&m_FileOffset,0,0);
    m_LowBuffer_RemainCounter  = 0;

	/* For Files that have been cut (Review Buffer file) we must seek to BOF */
	/* Currently not supported by this XTVFS Version 
	// For Stream file - seek to BOF 
	if (str)
	{
		// Seek to begin of file 
		stat = XTVFS_GetMinOffset(*(xtvfsFile*)handle,&xiSize);
		if(stat != XTVFS_SUCCEED)
		{
			//XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"XTVFS_GetMinOffset(handle %u) failed",*handle);  
			return XEXP_ERROR;
		}

		// If the result is not zero - update global pointer 
		if (!XI64Equal0(&xiSize))
		{
			// Set File Size
			//XI64GetLong(&xiSize,&fsHigh,&fsLow);
			//XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_FT,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"This is a RB File - Seek to BOF(%d,%u)",fsHigh,fsLow);  
			
			// Set next offset to read
			XI64Set(&m_FileOffset,&xiSize);
		}
	}*/
	
    return XEXP_OK;
}


int XExpPcXTVFS::Close(const void* handle)
{
    XI64 xiSize,newSize,xiOffset;
   unsigned int res =0;
   int ret = XEXP_OK; // return value

    if (m_FileType == XTVFS_FILE_TYPE_DATA_WRITE)
    {
        // Flush Data;
        res = XTVFS_Write ((xtvfsFile)handle, m_CopyBuffer, m_CopyBufferCounter, 0);
        if((res != m_CopyBufferCounter) || (res == 0))
        {
		    printf("\n XTVFS_Write failed");  
		    ret = XEXP_ERROR;
        }

    }

    if (m_FileType == XTVFS_FILE_TYPE_STREAM_WRITE)
    {
        // flush
        if (flushStream((xtvfsFile)handle) != 0)
            ret = XEXP_ERROR;

        // SetSize
		XTVFS_Seek((xtvfsFile)handle, 0, XFS_SEEK_MODE_END, &xiSize);
        //XTVFS_GetSize((xtvfsFile)handle,&xiSize);
        XI64SetLong(&xiOffset,0,m_LowBuffer_RemainCounter);
        XI64Sub(&newSize,&xiSize,&xiOffset);
        XTVFS_SetSize((xtvfsFile)handle,&newSize);
    }

    XTVFS_Close((xtvfsFile)handle);

    m_isFileOpen = false;
	return ret;
}

int XExpPcXTVFS::Read(const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size)
{
    if (m_FileType == XTVFS_FILE_TYPE_DATA_READ)
        return ReadData(handle,buffer,in_size,out_size);

    if (m_FileType == XTVFS_FILE_TYPE_STREAM_READ)
        return ReadStream(handle,buffer,in_size,out_size); 

    // error - should never reach here
    return XEXP_ERROR;
}


int XExpPcXTVFS::ReadStream(const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size)
{

    XI64 xi64Temp;
    XUSHORT xStat;
    XTVFSSTATUS fs;
    XULONG   pLow  = 0;
    XLONG    pHigh = 0;
    unsigned int LowReadSize;

    if (m_isFileOpen == false)
        return XEXP_ERROR;

    // if we read all from the buffer - fill the buffer from disk
    if (m_CopyBufferCounter == m_CopyBufferLength)
    {
        // Get LBA Pointer
        if (m_LowBuffer_RemainCounter == 0)
        {
            // set hoe much to read (2 Clusters)
            XI64SetLong(&m_LowBuffer_Size,0,LOW_BUFFER_SIZE);

            fs = XTVFS_GetContiguousAllocatedBlocks((xtvfsFile)handle,&m_FileOffset,&m_LowBuffer_Size,&m_LowBuffer_lba,0);
         
            if ((fs != XTVFS_SUCCEED) & ((m_LowBuffer_lba == 0) || (m_LowBuffer_lba == -1)))
		    {
                /* error*/
			    printf("\n Error on file Transfer");
                *out_size = 0;
                return 0;
		    }
            else  /* Normal - no error */
            {
                // get how much bytes we read
                XI64GetLong(&m_LowBuffer_Size,&pHigh,&pLow);
                 m_LowBuffer_RemainCounter = pLow;

                // Set next offset to read
                XI64Set(&xi64Temp,&m_FileOffset);
                XI64Add(&m_FileOffset,&xi64Temp,&m_LowBuffer_Size);
                
            }

        }

        if (m_LowBuffer_RemainCounter<IO_BUFFER_SIZE)
        {
            LowReadSize = m_LowBuffer_RemainCounter;
        }
        else
        {
            LowReadSize = IO_BUFFER_SIZE;
        }


        xStat =XHddLowRead(0, m_LowBuffer_lba, m_CopyBuffer, (XUSHORT)(LowReadSize/ SECTOR_SIZE));
	    if(xStat != X_OK)
        {
            printf("XHddLowRead failed\n "); 
            return 1;
	    }
        m_CopyBufferLength  = LowReadSize;
        m_LowBuffer_lba += (LowReadSize/ SECTOR_SIZE);
        m_LowBuffer_RemainCounter -= m_CopyBufferLength;
        m_CopyBufferCounter = 0;
        
    }


    // if we have in the buffer less than we ask for, we give only what we have got
    if ((m_CopyBufferLength-m_CopyBufferCounter)<in_size)
    {
        in_size = m_CopyBufferLength-m_CopyBufferCounter;
    }


    // Copy to user buffer
    memcpy(buffer,m_CopyBuffer+m_CopyBufferCounter,in_size);
    m_CopyBufferCounter += in_size;
    *out_size = in_size;

    return XEXP_OK;
}

int XExpPcXTVFS::ReadData(const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size)
{
    if (m_isFileOpen == false)
        return XEXP_ERROR;

    if (m_CopyBufferCounter == m_CopyBufferLength)
    {
        // read from source 
	    m_CopyBufferLength  = XTVFS_Read((xtvfsFile)handle, m_CopyBuffer, IO_BUFFER_SIZE);
        m_CopyBufferCounter = 0;
    }

    // if we have in the buffer less than we ask for, we give only what we have got
    if ((m_CopyBufferLength-m_CopyBufferCounter)<in_size)
    {
        in_size = m_CopyBufferLength-m_CopyBufferCounter;
    }

    // Copy to user buffer
    memcpy(buffer,m_CopyBuffer+m_CopyBufferCounter,in_size);
    
    m_CopyBufferCounter += in_size;
    *out_size = in_size;


	return XEXP_OK;
}

int XExpPcXTVFS::Write(const void* handle,char* buffer, unsigned int in_size,unsigned int* out_size)
{

    if (m_FileType == XTVFS_FILE_TYPE_DATA_WRITE)
        return WriteData(handle,buffer,in_size,out_size);

    if (m_FileType == XTVFS_FILE_TYPE_STREAM_WRITE)
        return WriteStream(handle,buffer,in_size,out_size); 


    // error - should never reach here
    return XEXP_ERROR;
}

int XExpPcXTVFS::WriteStream(const void* handle,char* buffer, unsigned int in_size,unsigned int* out_size)
{
    unsigned int write_size = 0;
    unsigned int remain  = in_size;
    unsigned int res =0;
    unsigned int written = 0;

    if (m_isFileOpen == false)
        return XEXP_ERROR;

    if (m_FileType != XTVFS_FILE_TYPE_STREAM_WRITE)
        return XEXP_ERROR;

    while (remain!=0)
    {

        // Check if we have enough space in the buffer
        if ((m_CopyBufferLength-m_CopyBufferCounter)<remain)
        {
            // if not, we write only how much that we can
            write_size = m_CopyBufferLength-m_CopyBufferCounter;
        }
        else
        {
            write_size = remain;
        }        

        // Copy from user buffer
        memcpy(m_CopyBuffer+m_CopyBufferCounter,buffer+written,write_size);
        m_CopyBufferCounter += write_size;
        written += write_size;
        remain  -= write_size;


         // if the buffer is full - flush
        if (m_CopyBufferLength == m_CopyBufferCounter)
        {
            if (flushStream((xtvfsFile)handle) != 0)
                return XEXP_ERROR;
        }
    }

    /* at this point remain is always zero */
    *out_size = in_size-remain;    

    return XEXP_OK;
}


int XExpPcXTVFS::WriteData(const void* handle,char* buffer, unsigned int in_size,unsigned int* out_size)
{
    unsigned int res =0;
    unsigned int write_size =0;
    unsigned int remain = in_size;
    unsigned int written = 0;

    if (m_isFileOpen == false)
        return XEXP_ERROR;

    if (m_FileType != XTVFS_FILE_TYPE_DATA_WRITE)
        return XEXP_ERROR;

    while (remain != 0)
    {

         // Check if we have enough space in the buffer
        if ((m_CopyBufferLength-m_CopyBufferCounter)<remain)
        {
            // if not, we write only how much that we can
            write_size = m_CopyBufferLength-m_CopyBufferCounter;
        }
        else
        {
            write_size = remain;

        }

        // Copy from user buffer
        memcpy(m_CopyBuffer+m_CopyBufferCounter,buffer+written,write_size);
        //*out_size = write_size;
        m_CopyBufferCounter += write_size;

        written += write_size;
        remain  -= write_size;


        // if the buffer is full - flush
        if (m_CopyBufferLength == m_CopyBufferCounter)
        {
            res = XTVFS_Write ((xtvfsFile)handle, m_CopyBuffer, m_CopyBufferCounter, 0);
            if((res != m_CopyBufferCounter) || (res == 0))
            {
		        printf("\n XTVFS_Write failed");  
		        return XEXP_ERROR;
            }
            m_CopyBufferCounter = 0;
        }   
    }

    /* at this point remain is always zero */
    *out_size = in_size-remain;
    
    

	return XEXP_OK;
}

// Delete File
int XExpPcXTVFS::Delete(const char* Path)
{
    char  xPath[XTVFS_MAX_PATH];

    _snprintf(xPath,XTVFS_MAX_PATH,Path);

    if (XTVFS_Delete(xPath) != XTVFS_SUCCEED)
        return XEXP_ERROR;

    return XEXP_OK;
}

// Remane File
int XExpPcXTVFS::Rename(const char* oldPath,char* newPath)
{
    char  xOldPath[XTVFS_MAX_PATH];
    char  xNewPath[XTVFS_MAX_PATH];

    _snprintf(xOldPath,XTVFS_MAX_PATH,oldPath);
    _snprintf(xNewPath,XTVFS_MAX_PATH,newPath);

   if (XTVFS_Rename(xOldPath,xNewPath) != XTVFS_SUCCEED)
      return XEXP_ERROR;

   return XEXP_OK;
}


// Make Directory
int XExpPcXTVFS::MkDir (const char* Path)
{
     char  xPath[XTVFS_MAX_PATH];
     int strLen = 0;

    _snprintf(xPath,XTVFS_MAX_PATH,Path);

    // remove last '\' (if exist?)
    strLen = strlen(xPath);
    if (xPath[strLen-1] == '\\')
        xPath[strLen-1] = 0;


    if (XTVFS_MkDir(xPath) != XTVFS_SUCCEED)
        return XEXP_ERROR;

    return XEXP_OK;
}


// Remove Directory
int XExpPcXTVFS::RmDir (const char* Path)
{	
    char  xPath[XTVFS_MAX_PATH];

    _snprintf(xPath,XTVFS_MAX_PATH,Path);

    if (XTVFS_RmDir(xPath) != XTVFS_SUCCEED)
        return XEXP_ERROR;

    return XEXP_OK;
}




/* PRIVATE WORKING FUNCTIONS */

int XExpPcXTVFS::flushStream(xtvfsFile handle)
{
    XTVFSSTATUS		stat = XTVFS_SUCCEED; 
    XSTATUS         xStat = X_OK;
    unsigned int    remain_size;
    unsigned int    write_size;


    /**************************************************************/
    /* Note: m_CopyBufferCounter must be multiply of SECTOR_SIZE  */
    /**************************************************************/

    remain_size = m_CopyBufferCounter;

    while (remain_size != 0)
    {
        // Check if allocated buffer is empty
        if (m_LowBuffer_RemainCounter == 0)
        {
      
            stat = XTVFS_GetFreeContiguousBlocks (handle, &m_LowBuffer_Size, &m_LowBuffer_lba, 0);
            if(stat)
            {
                printf("\n XTVFS_GetFreeContiguousBlocks failed"); 
                return 1;
	        }
	        if(m_LowBuffer_lba <= 0)
		        return 1;

            m_LowBuffer_RemainCounter = LOW_BUFFER_SIZE;

        }
   
    
        // if we have in the allocated buffer less than we want - we write only how much we can
        if (m_LowBuffer_RemainCounter > remain_size)
        {
            write_size = remain_size;
            remain_size = 0;
        }
        else
        {
            write_size = m_LowBuffer_RemainCounter;
            remain_size -= m_LowBuffer_RemainCounter;
        }
   
        // Direct driver writing
        xStat = XHddLowWrite(0, m_LowBuffer_lba, m_CopyBuffer, (XUSHORT)(write_size / SECTOR_SIZE));
	    if(xStat != X_OK)
        {
            printf("\n WriteFile failed"); 
            return 1;
	    }

        // Set next lba
        m_LowBuffer_lba += (write_size / SECTOR_SIZE);

        // update low buffer counter
        m_LowBuffer_RemainCounter -= write_size;
    }

    // reset counter
    m_CopyBufferCounter = 0;

    
    return 0;
}
