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

#ifndef _SAM_2_LNX_H_
#define _SAM_2_LNX_H_


/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "sam.h"
#include "sam_common.h"
	
	
/*****************************************************************************\
 \C API - Function bodies
\*****************************************************************************/
XLONG SamLnxfsOpen(XCHAR *path, XLONG flags,XI64 *pfilesize, XLONG* fileHandle );
XLONG SamLnxfsClose(XLONG fd);
XLONG SamLnxfsWrite(XLONG fd,  XCHAR * buffer, XLONG length_bytes,XLONG * bytes_write);
XLONG SamLnxfsRead(XLONG fd,XCHAR * buffer, XLONG length_bytes,XLONG * bytes_read);
XLONG SamLnxfsSeek(XLONG fd, XI64 *offset,XLONG seek_mode,XI64 * new_offset);
XLONG SamLnxfsRename(XCHAR *filename, XCHAR *newfile);
XLONG SamLnxfsDelete(XCHAR *filename);
#ifdef IRIS_EXTERNAL_FS_SUPPORT
XLONG SamLnxfsDeleteAll(XCHAR *path);
#endif
XLONG SamLnxfsMkdir(XCHAR *path);
XLONG SamLnxfsIsdir(  XCHAR * dir_path, XBOOL *is_dir);
XLONG SamLnxfsGetSize(XLONG fd, XI64 *size);
XLONG SamLnxfsGetDirSize(XCHAR *DirectoryPath,XI64 *DirSize);
XLONG SamLnxfsStat( XCHAR * path, SAMXTVFSFileStatus * fileStat);
XLONG SamLnxfsFileFlush(XLONG fd);
XLONG SamLnxfsEnumerateEx(XCHAR * root_search,XLONG match_flags,XCHAR * match_pattern,XLONG maxdepth,SAMENUMCB psamenumcb );
XLONG SamLnxfsTruncate( XLONG fd, XI64  *length);
XLONG SamLnxfsNotSupported(void *arg,...);
XLONG LnxToSamStatus( XLONG lnxStatus);
#endif


