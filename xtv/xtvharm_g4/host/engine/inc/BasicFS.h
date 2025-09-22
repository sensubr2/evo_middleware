// BasicFS.h: interface for the CBasicFS class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_BASICFS_H__12157038_B4F9_4695_B4F7_87377F5C8D59__INCLUDED_)
#define AFX_BASICFS_H__12157038_B4F9_4695_B4F7_87377F5C8D59__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_FILE_NAME    100
 
typedef enum _xFileStauts
{
	XF_STATUS_OPEN,
	XF_STATUS_CLOSE
} xFileStauts;

typedef enum _xFileType 
{
	XF_TYPE_FOLDER,
	XF_TYPE_FILE_DATA,
	XF_TYPE_FILE_VIDEO,
	XF_TYPE_DOTS,
	XF_TYPE_NONE
} xFileType;


typedef struct _xFileInfo
{
	char          szFileName[MAX_FILE_NAME];
	xFileStauts	  xfStatus;
	xFileType     xfType;
	unsigned int  iIcon;
}xFileInfo;

class CBasicFS  
{
public:
	CBasicFS();
	virtual ~CBasicFS();

	// Initialization functions
	virtual int FSOpenConnection(void* param) = 0;
	virtual int FSClose() = 0;

	virtual int GetDrives() = 0;


	// Exploration functions
	virtual int GetFirst(const char* Path) = 0;
	virtual int GetNextFile(xFileInfo* fileInfo) =0;
	virtual int GetDone() = 0;

	// File status
	virtual int GetFileInfo(const char* Path, char* xFileInfo) = 0;

	// file menipulation
	virtual int Create(const char* Path, int type, unsigned int* handle)  = 0;
	virtual int Open(const char* Path, int type, unsigned int* handle)  = 0;
	virtual int Close(int handle)						 = 0;
	virtual int Read(int handle, char* buffer, unsigned int in_size,unsigned int* out_size)	= 0;
	virtual int Write(int handle,char* buffer, unsigned int in_size,unsigned int* out_size) = 0;
	virtual int Delete(const char* Path)						 = 0;
	virtual int Rename(const char* oldPath,char* newPath)		 = 0;
};

#endif // !defined(AFX_BASICFS_H__12157038_B4F9_4695_B4F7_87377F5C8D59__INCLUDED_)
