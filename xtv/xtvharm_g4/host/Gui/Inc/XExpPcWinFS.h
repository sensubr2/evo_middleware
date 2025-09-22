// XExpPcWinFS.h: interface for the XExpPcWinFS class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_XEXPPCWINFS_H__DEEDCAC4_42D5_4DF5_A3E7_34CBFD9285EB__INCLUDED_)
#define AFX_XEXPPCWINFS_H__DEEDCAC4_42D5_4DF5_A3E7_34CBFD9285EB__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "XExpBaseFS.h"

class XExpPcWinFS : public XExpBaseFS  
{
public:
	XExpPcWinFS();
	virtual ~XExpPcWinFS();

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
    //CFileFind m_Finder;
	// CString   m_FinderPath;
	// CString   m_FinderFileName;
};

#endif // !defined(AFX_XEXPPCWINFS_H__DEEDCAC4_42D5_4DF5_A3E7_34CBFD9285EB__INCLUDED_)
