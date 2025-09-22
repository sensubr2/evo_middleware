// XExpPcWinFS.cpp: implementation of the XExpPcWinFS class.
//
//////////////////////////////////////////////////////////////////////





#include "..\INC\XExpPcWinFS.h"
#include <stdio.h>
#include <string.h>
#include <Windows.h>

//#include "stdafx.h"
//#error MyError

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

XExpPcWinFS::XExpPcWinFS()
{

}

XExpPcWinFS::~XExpPcWinFS()
{

}


// Initialization functions
int XExpPcWinFS::FSOpenConnection(void* param)
{
	char driveString[X_EXP_MAX_LOGICAL_DRIVE_NAME*X_EXP_MAX_LOGICAL_DRIVE_COUNT];
	char sDrive[X_EXP_MAX_LOGICAL_DRIVE_NAME];
	int i=0;
	int iCount    = 0;
	int driveType = 0;



	DWORD dw=GetLogicalDriveStrings(X_EXP_MAX_LOGICAL_DRIVE_NAME*X_EXP_MAX_LOGICAL_DRIVE_COUNT,(LPTSTR)driveString);
	while(i<(int)dw-1)
	{
		i+=sprintf(sDrive,"%s",(driveString+i));
		i++;

		// Get Dribe Type
		driveType = GetDriveType(sDrive);

		// Ignore Removable Disks
		if ((driveType == DRIVE_UNKNOWN) || (driveType == DRIVE_REMOVABLE))
			continue;

		// Up date global list
		sprintf(&m_logicalDrivesName[iCount][0],"%s",sDrive);
		iCount++;
	}

	m_logicalDrivesCount = iCount;
	return XEXP_OK;
}

int XExpPcWinFS::FSClose()
{
	return XEXP_OK;
}


// Tree exploration functions
int XExpPcWinFS::GetFirst(const char* Path,xFileInfo* fileInfo)
{
    HANDLE hSearch;
    HANDLE Temp = INVALID_HANDLE_VALUE;
  
    PWIN32_FIND_DATA pFileData = (PWIN32_FIND_DATA)new WIN32_FIND_DATA;
 
    
    hSearch = FindFirstFile(Path, pFileData); 
    if (hSearch == Temp) 
    { 
        delete (PWIN32_FIND_DATA)pFileData;
        fileInfo->pContext = NULL;
        fileInfo->pData    = NULL;
        return XEXP_ERROR; 
    } 

    fileInfo->pContext = (void*)hSearch;
    fileInfo->pData    = (void*)pFileData;


   
    return XEXP_OK;
}

/*
Return:
  Nonzero if there are more files;
  Zero if this is the last file, (and the previous call to GetNextFile return Nonzero) 
*/
int XExpPcWinFS::GetNextFile(xFileInfo* fileInfo)
{
    int temp = 0;
	   
    PWIN32_FIND_DATA pFileData = (PWIN32_FIND_DATA)fileInfo->pData; 

	// Set file name
	_snprintf(fileInfo->szFileName,X_EXP_MAX_FILE_NAME,pFileData->cFileName); 
	

	// Set file type
	if ((pFileData->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == FILE_ATTRIBUTE_DIRECTORY)
	{ 
        if ((temp = strcmp(pFileData->cFileName,"." )) == 0)
        {
            fileInfo->xfType = XF_TYPE_NONE;   // is nothing
        }
        else
        if ((temp = strcmp(pFileData->cFileName,"..")) == 0)
        {
            fileInfo->xfType = XF_TYPE_DOTS;   // is double	dots
        }
	    else 
        {
            fileInfo->xfType = XF_TYPE_FOLDER;    // is directory
        }
    }
    else
    {
        fileInfo->xfType = XF_TYPE_FILE;      // is file
    }
	
	// Set file status

	// TODO: ask Windows for the file status
	fileInfo->xfStatus = XF_STATUS_CLOSE;

	// find next file
    if (!FindNextFile((HANDLE)(fileInfo->pContext), pFileData)) 
        return 0; // no more files

    return 1;
}


int XExpPcWinFS::GetDone(xFileInfo* fileInfo)
{
    // delete search data
    if (fileInfo->pData!= 0)
        delete fileInfo->pData;
        
    FindClose((HANDLE)(fileInfo->pContext));
	return XEXP_OK;
}

// File status
int XExpPcWinFS::GetFileInfo(const char* Path, xFileInfo* pFileInfo)
{
//	HANDLE hFile;
	unsigned long fsHigh = 0;
	unsigned long fsLow  = 0 ;

    // MAX_PATH - define by windoes, the call to CreateFile must not exceed MAX_PATH 
	char fileName[MAX_PATH];
	strncpy(fileName,Path,MAX_PATH);


    // Find the file size 
	WIN32_FIND_DATA Finder;
	if (::FindFirstFile(fileName,&Finder) == INVALID_HANDLE_VALUE)
    {
        return XEXP_ERROR;
    }

    pFileInfo->fsHigh = Finder.nFileSizeHigh;
    pFileInfo->fsLow  = Finder.nFileSizeLow;


    if ((Finder.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == FILE_ATTRIBUTE_DIRECTORY)
	{
		// Is folder
		pFileInfo->xfType = XF_TYPE_FOLDER;
	}
	else
	{
		// assume - Is File
		pFileInfo->xfType = XF_TYPE_FILE;
	}

    // TODO: ask Windows for the file status
	pFileInfo->xfStatus = XF_STATUS_CLOSE;

    // TODO: 
	pFileInfo->szFileName[0] = '\n';


/*
	LPBY_HANDLE_FILE_INFORMATION lpFileInformation;




	// Open Source file
	hFile = CreateFile(
		  fileName,                      // file name
		  GENERIC_READ,                  // access mode
		  0,                             // share mode
		  0,                             // SD
		  OPEN_EXISTING,                 // how to create
		  FILE_ATTRIBUTE_NORMAL,         // file attributes
		  NULL                           // handle to template file
			);
	if(INVALID_HANDLE_VALUE == hFile)
	{
		printf("\n CreateFile failed");
		return 1;
	}

	// TODO: 
	pFileInfo->szFileName[0] = '\n';

	// Get file info
	GetFileInformationByHandle(hFile,lpFileInformation);

	
	if ((lpFileInformation->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == FILE_ATTRIBUTE_DIRECTORY)
	{
		// Is folder
		pFileInfo->xfType = XF_TYPE_FOLDER;
	}
	else
	{
		// assume - Is File
		pFileInfo->xfType = XF_TYPE_FILE;
	}

	// Set file size
	pFileInfo->fsLow  = lpFileInformation->nFileSizeLow;
	pFileInfo->fsHigh = lpFileInformation->nFileSizeHigh;


	// TODO: ask Windows for the file status
	pFileInfo->xfStatus = XF_STATUS_CLOSE;
*/
	return XEXP_OK;
}

/*******************************************************************************/
// file menipulation
/*******************************************************************************/

/* Open file for writing (stream or data)
   Always create new file, delete old file

   Return file handle, or zero if fail
*/
int XExpPcWinFS::Create(const char* Path, int type, void** handle)
{
	HANDLE hFile;

	// MAX_PATH - define by windoes, the call to CreateFile must not exceed MAX_PATH 
	char fileName[MAX_PATH];
	strncpy(fileName,Path,MAX_PATH);
	
	// open file on PC Win for stream or data writing
	hFile = CreateFile(
		  fileName,			     // file name
		  GENERIC_WRITE,         // access mode
		  0,                     // share mode
		  0,                     // SD
		  CREATE_ALWAYS,         // how to create
		  FILE_ATTRIBUTE_NORMAL, // file attributes
		  0                      // handle to template file
	);
	
	if(INVALID_HANDLE_VALUE == hFile)
	{
		printf("\n CreateFile failed");
		return XEXP_ERROR;
	}

	*handle = (void*)hFile;
	return XEXP_OK;
}


int XExpPcWinFS::Open(const char* Path, int type, void** handle)
{
	HANDLE hFile;

	// MAX_PATH - define by windoes, the call to CreateFile must not exceed MAX_PATH 
	char fileName[MAX_PATH];
	strncpy(fileName,Path,MAX_PATH);

	// Open Source file
	hFile = CreateFile(
		  fileName,                      // file name
		  GENERIC_READ,                  // access mode
		  0,                             // share mode
		  0,                             // SD
		  OPEN_EXISTING,                 // how to create
		  FILE_ATTRIBUTE_NORMAL,         // file attributes
		  NULL                           // handle to template file
			);
	if(INVALID_HANDLE_VALUE == hFile){
		printf("\n CreateFile failed");
		return XEXP_ERROR;
	}

	*handle = (void*)hFile;

	return XEXP_OK;
}


int XExpPcWinFS::Close(const void* handle)
{
	HANDLE hfile = (HANDLE)handle;  // handle to file  
	CloseHandle(hfile);
	return 0;
}


int XExpPcWinFS::Read(const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size)
{
	HANDLE hfile = (HANDLE)handle;  // handle to file  
	int res = 0;

	// read from source
	res = ReadFile(
		  hfile,           // handle to file
		  (void*)buffer,   // data buffer
		  (DWORD)in_size,         // number of bytes to read
		  (LPDWORD)out_size,        // number of bytes readen
		  0                // overlapped buffer
		);

	// checks if read succeed
	if(res == 0)
	{
		printf("\n ReadFile failed");
		return XEXP_ERROR;
	}

	return XEXP_OK;
}

int XExpPcWinFS::Write(const void* handle,char* buffer, unsigned int in_size,unsigned int* out_size)
{
	int res = 0;
	HANDLE hfile = (HANDLE)handle;  // handle to file  
	
	// write to windows file
	res = WriteFile(
		  hfile ,           // handle to file
		  (void*) buffer,   // data buffer
		  (DWORD)in_size,	// number of bytes to write
		  (LPDWORD)out_size,// number of bytes written
		  0					// overlapped buffer
		);
	if(res == 0)
	{
		printf("\n WriteFile failed");  
		return XEXP_ERROR;
	}

	return XEXP_OK;
}


int XExpPcWinFS::Delete(const char* Path)
{
    if(DeleteFile(Path) == 0)
        return XEXP_ERROR; // Error

    return XEXP_OK;  // OK
}


int XExpPcWinFS::Rename(const char* oldPath,char* newPath)
{
    if(MoveFile(oldPath,newPath) == 0)
        return XEXP_ERROR; // Error

    return XEXP_OK;  // OK
}


int XExpPcWinFS::MkDir (const char* Path)
{
    if(CreateDirectory(Path,NULL) == 0)
        return XEXP_ERROR; // Error

    return XEXP_OK;  // OK
}


int XExpPcWinFS::RmDir (const char* Path)
{	
    if(RemoveDirectory(Path) == 0)
        return XEXP_ERROR; // Error

    return XEXP_OK;  // OK
}
