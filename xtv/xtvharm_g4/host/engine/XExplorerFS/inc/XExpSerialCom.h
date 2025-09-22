// XExpSerialCom.h: interface for the XExpSerialCom class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_XEXPSERIALCOM_H__C4B98D1A_4F9E_4B3A_9D1C_56DB5A003235__INCLUDED_)
#define AFX_XEXPSERIALCOM_H__C4B98D1A_4F9E_4B3A_9D1C_56DB5A003235__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "XExpBaseFS.h"

#define XTVFS_MAX_PATH     300
#define MAX_ITEMS_IN_PATH  200

//#define SECTOR_SIZE 512
//#define STREAM_ALLOCATION_UNIT 3008
//#define DATA_ALLOCATION_UNIT   64

//#define IO_BUFFER_SIZE     SECTOR_SIZE * 32
//#define LOW_BUFFER_SIZE    (SECTOR_SIZE * STREAM_ALLOCATION_UNIT * 2)

class XExpSerialCom : public XExpBaseFS  
{
private:

    typedef struct _dirObject 
    {
        char       parentPath[XTVFS_MAX_PATH];
        int        numOfItems;
        int        nextItem;
        xFileInfo  fileInfo[MAX_ITEMS_IN_PATH]; 
    }DirObject; 

public:

	XExpSerialCom();
	virtual ~XExpSerialCom();

	// Initialization functions
	int FSOpenConnection(void* param);
	int FSClose(void);

	// Tree exploration functions
	int GetFirst   (const char* Pattern,xFileInfo* fileInfo);
	int GetNextFile(xFileInfo* fileInfo);
	int GetDone    (xFileInfo* fileInfo);

	// File status
	int GetFileInfo(const char* Path, xFileInfo* pFileInfo);

	// file manipulation
	int Create(const char* Path, int type, void** handle);
	int Open(const char* Path, int type, void** handle);
	int Close(const void* handle);
	int Read(const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size);
	int Write(const void* handle,char* buffer, unsigned int in_size,unsigned int* out_size);
	int Delete(const char* Path);
	int Rename(const char* oldPath,char* newPath);
    int MkDir (const char* Path);
    int RmDir (const char* Path);


private:
	bool              m_isOpenConnection;
    //bool              m_taskRunning;
    DirObject         m_WorkingDirObject;
    bool              m_FileReadOpen;
    bool              m_FileWriteOpen;
    

    int WaitForComplete(void);


};

#endif // !defined(AFX_XEXPSERIALCOM_H__C4B98D1A_4F9E_4B3A_9D1C_56DB5A003235__INCLUDED_)
