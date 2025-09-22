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

#if defined(A3_PLATFORM)
	#define STREAM_ALLOCATION_UNIT (6110)
#elif defined(DVB_PLATFORM)
    #define STREAM_ALLOCATION_UNIT (3008)
#elif defined(DSS_PLATFORM)
    #ifdef ST5528
        #define STREAM_ALLOCATION_UNIT (4224)
    #else
        #define STREAM_ALLOCATION_UNIT (4160)
	#endif
#else
#error STREAM_ALLOCATION_UNIT not defined !!!
#endif



#define XTVFS_MAX_PATH  300

#define SECTOR_SIZE 512
//#define STREAM_ALLOCATION_UNIT 3008
#define DATA_ALLOCATION_UNIT   64

#define IO_BUFFER_SIZE     SECTOR_SIZE * 32
#define LOW_BUFFER_SIZE    (SECTOR_SIZE * STREAM_ALLOCATION_UNIT * 2)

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


    int flushStream(xtvfsFile handle);

	bool              m_isXtvFsPCInitialized;
    int               m_FileType;
    char              m_CopyBuffer[IO_BUFFER_SIZE];
    bool              m_isFileOpen;
    unsigned int      m_CopyBufferCounter;
    unsigned int      m_CopyBufferLength;

    unsigned int      m_LowBuffer_RemainCounter;
    LBA               m_LowBuffer_lba;
    XI64              m_LowBuffer_Size;

    XI64              m_FileOffset;


};

#endif // !defined(AFX_XEXPPCXTVFS_H__C4B98D1A_4F9E_4B3A_9D1C_56DB5A003235__INCLUDED_)
