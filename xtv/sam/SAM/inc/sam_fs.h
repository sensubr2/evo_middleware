 /********************************************************************************\
 Copyright (C) 2011  : NDS Ltd.
 
 P R O P R I E T A R Y        C O N F I D E N T I A L
 
 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published,adapted
 or reproduced in any form or disclosed or issued to any third party.
 
 ===========================================================================
 \Purpose: SAM FS Header
 
 ===========================================================================
 
 \*****************************************************************************/

#ifndef _SAM_FS_H_
#define _SAM_FS_H_


/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "sam.h"
	
	
/*****************************************************************************\
 \C API - Function bodies
\*****************************************************************************/

XLONG SamXtvfsOpen(XCHAR *path, XLONG flags,XI64 *filesize, XLONG* fileHandle );
XLONG SamXtvfsWrite(XLONG fd,  XCHAR * buffer, XLONG length_bytes, XLONG * bytes_written);
XLONG SamXtvfsRead(XLONG fd,  XCHAR * buffer, XLONG length_bytes,XLONG * bytes_read);
XLONG SamXtvfsClose(XLONG fd);
XLONG SamXtvfsGetSize(XLONG sam_handle, XI64 * size);
XLONG SamXtvfsRename ( XCHAR *old_name,  XCHAR * new_name);
XLONG SamXtvfsMkdir( XCHAR * dir_path);
XLONG SamXtvfsRmdir( XCHAR * dir_path);
XLONG SamXtvfsIsdir(  XCHAR * dir_path, XBOOL *is_dir);
XLONG SamXtvfsSeek(XLONG fd, XI64 *offset,XLONG seek_mode,XI64 * new_offset);
XLONG SamXtvfsDelete( XCHAR * path);
XLONG SamXtvfsTruncate(XLONG fd, XI64 * new_size);
XLONG SamXtvfsSetsize(XLONG fd, XI64 * new_size);
XLONG SamXtvfsFileDivide(XLONG fd, XULONG size,XCHAR *filename);
XLONG SamXtvfsFileFlush(XLONG fd );

XLONG SamXtvfsStat( XCHAR * path, SAMXTVFSFileStatus * fileStat);
XLONG SamXtvfsGetDirSize( XCHAR * path, XI64 * dir_size);
XLONG SamXtvfsGfirst( xtvfsStatusObject*	statobj,XCHAR* pattern );
XLONG SamXtvfsGetDPtnSize( char *pPartPath,XTVFSSpaceInfo *diskInfo, XLONG* pAadditionalConstSize );

XLONG SamXtvfsGnext(xtvfsStatusObject*	statobj);
XLONG SamXtvfsGdone(xtvfsStatusObject*	statobj);
XLONG SamXtvfsEnumerate(XCHAR * root_search,XLONG match_flags,XCHAR * match_pattern,XLONG maxdepth,XLONG context,XTVENUMCB pxtvenumcb );
XLONG SamXtvfsGetMinOffset(  XLONG fd, XI64*	pnumbytes);
XLONG SamXtvfsDiskFreeSpace(char * pPartPath,XTVFSSpaceInfo * diskInfo);
XLONG SamXtvfsFreeContiguousBlocks(XLONG sam_handle,XI64 * pnumbytes,LBA * lba,XTVFSDMACB pdmacompletecb);
XLONG SamXtvfsNotSupported(void *arg,...);
XLONG SamXtvfsGetDirSizeRecursive(XCHAR * DirectoryPath,XI64 * DirSize);



#endif

