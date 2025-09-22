#include <windows.h>
#include <stdio.h>
#include <assert.h>
#include "XtvTypes.h"
#include "XTVFS.h"
#include "XtvHD.h"
#include "transfer.h"
#include "pcdisk.h"

#define CHECK( name ) if(XTVFS_SUCCEED == stat) printf("\n+++ %s suceeded \n", #name); else {printf(" \n--- %s failed !!! \n", #name);}

#define BUFFER_SIZE				(STREAM_ALLOCATION_UNIT * 512)
#define MAX_FILE_WRITE			(1024)

typedef void XTVFSPC_CLBK_FUNC(unsigned long func_id,void *data,unsigned long length);
static XTVFSPC_CLBK_FUNC *gCallBackFunc=NULL;
void SetXtvFsPcCallBackFunction(XTVFSPC_CLBK_FUNC *callBackFunc)
{
	gCallBackFunc=callBackFunc;
}

int CopyStream2PC(char* name)
{
	xtvfsFile 		handleR;
	HANDLE			handle;
	XI64			offset, size;
	long			high;
	unsigned long	low;
	BOOL			res;
	XTVFSSTATUS		stat;
	LBA				lba;
	char*			buf;
	unsigned long	name_counter=0,writes_counter=0;
	char			tmpName[200];

	printf("\n CopyStream2PC: file %s \n", name);
	stat = CheckStreamFileSize(name);
	CHECK(CheckStreamFileSize);
	if(stat)
		return 0;
	stat = XTVFS_Open(name,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY ,0,&handleR);
	CHECK(XTVFS_Open for read1);
	if(stat)
		return 0;


	handle = CreateFile(
		  name,                         // file name
		  GENERIC_WRITE,                      // access mode
		  0,                          // share mode
		  0, // SD
		  CREATE_ALWAYS,                // how to create
		  FILE_ATTRIBUTE_NORMAL,                 // file attributes
		  0                        // handle to template file
			);
	if(INVALID_HANDLE_VALUE == handle){
		printf("\n CreateFile failed");
		return 0;
	}
	buf = VirtualAlloc( 0, BUFFER_SIZE, MEM_COMMIT, PAGE_READWRITE); 

	XI64SetLong(&size, 0, BUFFER_SIZE);
	XI64SetLong(&offset, 0, 0);
	
	while(!stat || (lba > 0)){
		/*SWaksman 8/18/2002*/
		if(writes_counter >= MAX_FILE_WRITE)
		{
			CloseHandle(handle);
			name_counter++;
			sprintf(tmpName,"%s.%d.ext_file.str",name,name_counter);
			handle = CreateFile(
							  tmpName,                         // file name
							  GENERIC_WRITE,                      // access mode
							  0,                          // share mode
							  0, // SD
							  CREATE_ALWAYS,                // how to create
							  FILE_ATTRIBUTE_NORMAL,                 // file attributes
							  0                        // handle to template file
								);
			writes_counter=0;
		}
		stat = XTVFS_GetContiguousAllocatedBlocks (handleR, &offset, &size, &lba, 0);
		CHECK(XTVFS_GetContiguousAllocatedBlocks);
		if(!stat || (lba > 0))
		{
			XHddLowRead(0, lba, buf, STREAM_ALLOCATION_UNIT);
			CHECK(XHddLowRead);
			XI64GetLong(&size, &high, &low);
			res = WriteFile(
				  handle ,          // handle to file
				  buf,              // data buffer
				  low,				// number of bytes to write
				  &low,				// number of bytes written
				  0					// overlapped buffer
				);
			if(!res){
				printf("\n WriteFile failed");  
				break;
			}
			XI64Add(&offset, &offset, &size);

			/*SWaksman 8/18/2002*/
			writes_counter++;

			/*SWaksman 2/21/02*/
			if(gCallBackFunc!=NULL)
				gCallBackFunc(100/*IncProgressBar*/,NULL,0);
			/*SWaksman 2/21/02*/
		}
	}
	XTVFS_Close(handleR);
	CloseHandle(handle);
	VirtualFree(buf, BUFFER_SIZE, MEM_DECOMMIT | MEM_RELEASE);
	return res;
}

int CopyStream2STB(char* name)
{
	xtvfsFile 		handle;
	HANDLE			handleR;
	XI64			 size;
	unsigned long	low;
	BOOL			res = 1;
	XTVFSSTATUS		stat;
	LBA				lba;
	char*			buf;
	unsigned long	name_counter=0,finish_files=0;
	char			tmpName[200],baseName[200],*found_dotstr;

	/*SWaksman 8/18/2002*/
	if(strstr(_strlwr(name),".ext_file.str"))
	{
		found_dotstr=strstr(_strlwr(name),".str.");
		memcpy(baseName,name,(found_dotstr+4-name));
		baseName[(found_dotstr+4-name)]='\0';
	}
	else
		strcpy(baseName,name);


	printf("\n CopyStream2STB: file %s \n", baseName);
	stat = XTVFS_Open(baseName,XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE+XFS_MODE_READ + XFS_MODE_TRUNCATE + XFS_MODE_VFS , 0, &handle);
	CHECK(XTVFS_Open for write);
	if(stat)
		return 0;

	handleR = CreateFile(
		  baseName,                         // file name
		  GENERIC_READ,                      // access mode
		  0,                          // share mode
		  0, // SD
		  OPEN_EXISTING,                // how to create
		  FILE_ATTRIBUTE_NORMAL,                 // file attributes
		  NULL                        // handle to template file
			);
	if(INVALID_HANDLE_VALUE == handleR){
		printf("\n CreateFile failed");
		return 0;
	}

	buf = VirtualAlloc( 0, BUFFER_SIZE, MEM_COMMIT, PAGE_READWRITE); 
	XI64SetLong(&size, 0, BUFFER_SIZE);
	while(!finish_files)
	{
		while(res && low)
		{
			res = ReadFile(
				  handleR ,                    // handle to file
				  buf,                // data buffer
				  BUFFER_SIZE,     // number of bytes to read
				  &low,  // number of bytes readen
				  0        // overlapped buffer
				);
			if(!res){
				printf("\n ReadFile failed");  
				break;
			}
			if(!low)
				break;
			stat = XTVFS_GetFreeContiguousBlocks (handle, &size, &lba, 0);
			CHECK(XTVFS_GetFreeContiguousBlocks);

			/*SWaksman 8/19/2002*/
			if(lba <= 0)
				return 0;

			if(low != BUFFER_SIZE){
				XI64 newOffset;
				XTVFS_Seek(handle, 0, XFS_SEEK_MODE_END, &newOffset);
				XI64Sub(&newOffset, &newOffset, &size);
				XI64SetLong(&size, 0, low);
				XI64Add(&newOffset, &newOffset, &size);
				XTVFS_SetSize(handle, &newOffset);
			}
			
			stat = XHddLowWrite(0, lba, buf, (XUSHORT)(low / 512));
			CHECK(XHddLowWrite);
			if(stat){
				printf("\n WriteFile failed");  
				break;
			}
			/*SWaksman 2/21/02*/
			if(gCallBackFunc!=NULL)
				gCallBackFunc(100/*IncProgressBar*/,NULL,0);
			/*SWaksman 2/21/02*/

		}
		CloseHandle(handleR);
		name_counter++;
		sprintf(tmpName,"%s.%d.ext_file.str",baseName,name_counter);
		handleR = CreateFile(
			  tmpName,                         // file name
			  GENERIC_READ,                      // access mode
			  0,                          // share mode
			  0, // SD
			  OPEN_EXISTING,                // how to create
			  FILE_ATTRIBUTE_NORMAL,                 // file attributes
			  NULL                        // handle to template file
				);
		if(INVALID_HANDLE_VALUE == handleR)
			finish_files=1;
		else
		{
			res=1;
			low=1;
		}
	}
	XTVFS_Close(handle);
	VirtualFree(buf, BUFFER_SIZE, MEM_DECOMMIT | MEM_RELEASE);
	return res && (!stat);
}

int CopyData2PC(char* name)
{
	xtvfsFile 		handleR;
	HANDLE			handle;
	XI64			offset, size;
	unsigned long	low;
	BOOL			res;
	XTVFSSTATUS		stat;
	int				numbytes = 1;
	char*			buf;

	printf("\n CopyData2PC: file %s \n", name);
	stat = CheckDataFileSize(name);
	CHECK(CheckDataFileSize);
	if(stat)
		return 0;
	stat = XTVFS_Open(name,XFS_MODE_READ + XFS_MODE_RD_ONLY ,0,&handleR);
	CHECK(XTVFS_Open for read1);
	if(stat)
		return 0;

	handle = CreateFile(
		  name,                         // file name
		  GENERIC_WRITE,                      // access mode
		  0,                          // share mode
		  0, // SD
		  CREATE_ALWAYS,                // how to create
		  FILE_ATTRIBUTE_NORMAL,                 // file attributes
		  0                        // handle to template file
			);
	if(INVALID_HANDLE_VALUE == handle){
		printf("\n CreateFile failed");
		return 0;
	}

	buf = VirtualAlloc( 0, BUFFER_SIZE, MEM_COMMIT, PAGE_READWRITE); 
	XI64SetLong(&size, 0, BUFFER_SIZE);
	XI64SetLong(&offset, 0, 0);
	while(numbytes){
		numbytes = XTVFS_Read(handleR, buf, BUFFER_SIZE);
		if(numbytes <= 0)
			break;
		res = WriteFile(
			  handle ,                    // handle to file
			  buf,                // data buffer
			  numbytes,     // number of bytes to write
			  &low,  // number of bytes written
			  0        // overlapped buffer
			);
		if(!res){
			printf("\n WriteFile failed");  
			break;
		}
		/*SWaksman 2/21/02*/
		if(gCallBackFunc!=NULL)
			gCallBackFunc(100/*IncProgressBar*/,NULL,0);
		/*SWaksman 2/21/02*/
	}
	XTVFS_Close(handleR);
	CloseHandle(handle);
	VirtualFree(buf, BUFFER_SIZE, MEM_DECOMMIT | MEM_RELEASE);
	return 1;
}

int CopyData2STB(char* name)
{
	xtvfsFile 		handle;
	HANDLE			handleR;
	XI64			offset, size;
	long			high;
	unsigned long	low;
	BOOL			res = 1;
	XTVFSSTATUS		stat;
	char*			buf;

printf("\n CopyData2STB: file %s \n", name);
	stat = XTVFS_Open(name,XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE+XFS_MODE_READ + XFS_MODE_TRUNCATE, 0, &handle);
	CHECK(XTVFS_Open for write);
	if(stat)
		return 0;

	handleR = CreateFile(
		  name,                         // file name
		  GENERIC_READ,                      // access mode
		  0,                          // share mode
		  0, // SD
		  OPEN_EXISTING,                // how to create
		  FILE_ATTRIBUTE_NORMAL,                 // file attributes
		  NULL                        // handle to template file
			);
	if(INVALID_HANDLE_VALUE == handleR){
		LPVOID lpMsgBuf;
		FormatMessage( 
			FORMAT_MESSAGE_ALLOCATE_BUFFER | 
			FORMAT_MESSAGE_FROM_SYSTEM | 
			FORMAT_MESSAGE_IGNORE_INSERTS,
			NULL,
			GetLastError(),
			MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), // Default language
			(LPTSTR) &lpMsgBuf,
			0,
			NULL 
		);
		printf("\n CreateFile failed: %s", lpMsgBuf);
		LocalFree( lpMsgBuf );
		return 0;
	}

	buf = VirtualAlloc( 0, BUFFER_SIZE, MEM_COMMIT, PAGE_READWRITE); 
	XI64SetLong(&size, 0, BUFFER_SIZE);
	XI64SetLong(&offset, 0, 0);
	low = 1; /* start with low = true */
	while(res && low){
		res = ReadFile(
			  handleR ,                    // handle to file
			  buf,                // data buffer
			  BUFFER_SIZE,     // number of bytes to read
			  &low,  // number of bytes readen
			  0        // overlapped buffer
			);
		if(!low)
			break;
		high = XTVFS_Write (handle, buf, low, 0);
		if(!high){
			printf("\n XTVFS_Write failed");  
			break;
		}
	}
	/*SWaksman 2/21/02*/
	if(gCallBackFunc!=NULL)
		gCallBackFunc(100/*IncProgressBar*/,NULL,0);
	/*SWaksman 2/21/02*/
	XTVFS_Close(handle);
	CloseHandle(handleR);
	VirtualFree(buf, BUFFER_SIZE, MEM_DECOMMIT | MEM_RELEASE);
	return high;
}

int Move2PCEnum(char *path, xtvfsStatusObject *pstat)
{
	int ret;
	char *ext;
	ext = strrchr(pstat->filename, '.');
	if(ext){ 
		if(!_stricmp(ext, ".str")){
			ret = CopyStream2PC(pstat->filename);
			return 0;
		}
		else if(!_stricmp(ext, ".ext"))
			return 0;
	}
	ret = CopyData2PC(pstat->filename);
	if(!ret)
		return 1;
	return 0;
}

int CopyDir2Pc(char* name)
{
	XTVFSSTATUS			stat;

	stat = XTVFS_setCWD(name);
	SetCurrentDirectory(name);
	stat = XTVFS_Enumerate(".",XTVFS_MATCH_FILES,"*", 1, Move2PCEnum);
	if(stat){
		printf("\n XTVFS_Enumerate failed, aborted"); 
		return 0;
	}
	return !stat;
}

int CopyDir2Stb(char* name)
{ 
	HANDLE				handle;
	WIN32_FIND_DATA		FindFileData;
	int				ret;

	handle = FindFirstFile("*.*", &FindFileData);
	if(INVALID_HANDLE_VALUE != handle){
		ret = 1; /* start with ret == true */
		while(ret){
			if(!(FILE_ATTRIBUTE_DIRECTORY & FindFileData.dwFileAttributes)){
				char *ext;
				ext = strrchr(FindFileData.cFileName, '.');
				if(ext && !_stricmp(ext, ".str"))
					ret = CopyStream2STB(FindFileData.cFileName);
				else
					ret = CopyData2STB(FindFileData.cFileName);
				if(!ret)
					return 0;
			}
			ret = FindNextFile(handle, &FindFileData);
		}
	}
	FindClose(handle);
	printf("\n finished !!!");  
	return 1;
}

