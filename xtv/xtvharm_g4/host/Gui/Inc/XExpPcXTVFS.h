// XExpPcXTVFS.h: interface for the XExpPcXTVFS class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_XEXPPCXTVFS_H__C4B98D1A_4F9E_4B3A_9D1C_56DB5A003235__INCLUDED_)
#define AFX_XEXPPCXTVFS_H__C4B98D1A_4F9E_4B3A_9D1C_56DB5A003235__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "XExpBaseFS.h"
#include "..\INC\XTVFSAPI.h"

#define XTVFS_MAX_PATH  300
#define IO_BUFFER_SIZE  (512*3008)



class XExpPcXTVFS : public XExpBaseFS  
{
public:
	XExpPcXTVFS();
	virtual ~XExpPcXTVFS();

	// Initialization functions
	int FSOpenConnection(void* param);
	int FSClose(void);

	// Tree exploration functions
	int GetFirst   (const char* Pattern,xFileInfo* fileInfo);
	int GetNextFile(xFileInfo* fileInfo);
	int GetDone    (xFileInfo* fileInfo);

	// File status
	int GetFileInfo(const char* Path, xFileInfo* pFileInfo);

	// file menipulation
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
  	int ReadData(const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size);
	int WriteData(const void* handle,char* buffer, unsigned int in_size,unsigned int* out_size);
    int ReadStream(const void* handle, char* buffer, unsigned int in_size,unsigned int* out_size);
	int WriteStream(const void* handle,char* buffer, unsigned int in_size,unsigned int* out_size);



	bool              m_isXtvFsPCInitialized;
	xtvfsStatusObject m_xtvfxStatObj;
	char              m_explorerPath[XTVFS_MAX_PATH];
    int               m_FileType;
    char              m_CopyBuffer[IO_BUFFER_SIZE];
    bool              m_isFileOpen;
    unsigned int      m_CopyBufferCounter;
    unsigned int      m_CopyBufferLength;


};

#endif // !defined(AFX_XEXPPCXTVFS_H__C4B98D1A_4F9E_4B3A_9D1C_56DB5A003235__INCLUDED_)
