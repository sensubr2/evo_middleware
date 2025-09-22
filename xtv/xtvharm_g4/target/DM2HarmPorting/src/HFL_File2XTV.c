/*HFL_File2XTV.c*/

#include "HFL_FileMgr.h"
#include "HFL_DataMgr.h"

#define DEBUG_ID_VARIABLE   idDebugMgr_DataMgr
/*
support the following:
 res = HFL_File_Open(strFilename, HFL_FILEOPEN_RDONLY, &fdDB);
  res = HFL_File_Seek(fdDB, 0, HFL_FILEWHENCE_END, &szFile);
   res = HFL_File_Seek(fdDB, 0, HFL_FILEWHENCE_SET, &ixOffset);
   (void)HFL_File_Read(fdDB, strDBBuffer, szFile, &cnBytesRead);
(void)HFL_File_Close(fdDB);
 
 */
HFL_ResultT HFL_File_Open(const char* kstrPath, HFL_FileOpenFlagsT Flags, HFL_FileT* pfdResult)
{
	
	XTVFSSTATUS fs_rc;
	XI64 null64;
	XI64SetLong(&null64,0,0);
 
	fs_rc=XFS_Open((char*)kstrPath,Flags,&null64,pfdResult);
	
	if(fs_rc!=XTVFS_SUCCEED)
		return HFL_MAKE_RETURN(DEBUG_ID_VARIABLE, eHFLRT_Error_Operation, 0);
		
	return HFL_MAKE_RETURN(DEBUG_ID_VARIABLE, eHFLRT_Success, 0);		
}

HFL_ResultT HFL_File_Close(HFL_FileT fd)
{

	XTVFSSTATUS fs_rc;
	fs_rc=XTVFS_Close(fd);
	
	if(fs_rc!=XTVFS_SUCCEED)
		return HFL_MAKE_RETURN(DEBUG_ID_VARIABLE, eHFLRT_Error_Operation, 0);
		
	return HFL_MAKE_RETURN(DEBUG_ID_VARIABLE, eHFLRT_Success, 0);
}

HFL_ResultT HFL_File_Read(HFL_FileT fd, void* pvBuffer, HFL_FileParamBytesT cnBytesToRead,
                          HFL_FileResultBytesT* pcnBytesRead)
{

	*pcnBytesRead=XTVFS_Read(fd,pvBuffer,cnBytesToRead);
	
	return HFL_MAKE_RETURN(DEBUG_ID_VARIABLE, eHFLRT_Success, 0);
}

/*This seek implelemtation can only seek below 2GB files, but that is more than i need to handle databases*/
HFL_ResultT HFL_File_Seek(HFL_FileT fd, HFL_FileOffsetBytesT Offset, HFL_FileWhenceT eWhence,
                          HFL_FileOffsetBytesT* pNewOffset)
{
	XTVFSSTATUS fs_rc;
	XI64 inOffset;
	XI64 outOffset;
	XLONG	dummy;
	XI64SetLong(&inOffset,0,Offset);
	
	fs_rc=XTVFS_Seek(fd,&inOffset,(XFS_SEEK_MODE)eWhence,&outOffset);
	
	if(fs_rc!=XTVFS_SUCCEED)
		return HFL_MAKE_RETURN(DEBUG_ID_VARIABLE, eHFLRT_Error_Operation, 0);
	
	XI64GetLong(&outOffset,&dummy,(XULONG*)pNewOffset);
	return HFL_MAKE_RETURN(DEBUG_ID_VARIABLE, eHFLRT_Success, 0);
}
