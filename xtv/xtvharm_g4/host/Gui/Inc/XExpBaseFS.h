// XExpBaseFS.h: interface for the XExpBaseFS class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_XEXPBASEFS_H__7C467B1C_8836_446C_893A_DE95184D4CF6__INCLUDED_)
#define AFX_XEXPBASEFS_H__7C467B1C_8836_446C_893A_DE95184D4CF6__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


// Max file name length (w/o path)
#define X_EXP_MAX_FILE_NAME             100
#define X_EXP_MAX_LOGICAL_DRIVE_NAME    10
#define X_EXP_MAX_LOGICAL_DRIVE_COUNT   32   /* there is only 26 charcters in english) */

#define XEXP_ERROR  1
#define XEXP_OK     0

// file current status
typedef enum
{
	XF_STATUS_OPEN,
	XF_STATUS_CLOSE
} xFileStauts;

// the type of the file
typedef enum
{
	XF_TYPE_FOLDER,
	XF_TYPE_FILE,
	XF_TYPE_DOTS,
	XF_TYPE_NONE
} xFileType;


typedef struct _xFileInfo
{
	char          szFileName[X_EXP_MAX_FILE_NAME];
	xFileStauts	  xfStatus;
	xFileType     xfType;
	unsigned long fsHigh;
	unsigned long fsLow;
    void         *pContext;
    void         *pData;
}xFileInfo;




class XExpBaseFS  
{
public:
	XExpBaseFS();
	virtual ~XExpBaseFS();
	// Initialization functions
	virtual int FSOpenConnection(void* param) = 0;
	virtual int FSClose(void)= 0;

	// return nunber of driver
	int GetNumOfDrives(void);
	int GetDrives(int iLogicalDrive,char* szDriveName,int length);


	// Tree exploration functions
	virtual int GetFirst(const char* Path,xFileInfo* fileInfo) = 0;
	virtual int GetNextFile(xFileInfo* fileInfo) =0;
	virtual int GetDone(xFileInfo* fileInfo) = 0;

	// File status
	virtual int GetFileInfo(const char* Path, xFileInfo* pFileInfo) = 0;

	// file menipulation
	virtual int Create(const char* Path, int type, void** handle)  = 0;
	virtual int Open(const char* Path, int type, void** handle)  = 0;
	virtual int Close(const void* handle)						 = 0;
	virtual int Read(const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size)	= 0;
	virtual int Write(const void* handle,char* buffer, unsigned int in_size,unsigned int* out_size) = 0;
	virtual int Delete(const char* Path)						 = 0;
	virtual int Rename(const char* oldPath,char* newPath)		 = 0;
    virtual int MkDir (const char* Path)= 0;
    virtual int RmDir (const char* Path)= 0;


protected:
	char m_logicalDrivesName[X_EXP_MAX_LOGICAL_DRIVE_COUNT][X_EXP_MAX_LOGICAL_DRIVE_NAME];
	int  m_logicalDrivesCount;
};

#endif // !defined(AFX_XEXPBASEFS_H__7C467B1C_8836_446C_893A_DE95184D4CF6__INCLUDED_)
