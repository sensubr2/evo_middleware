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

#ifndef _SAM_2_ARA_H_
#define _SAM_2_ARA_H_


/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "sam.h"
	
	
/*****************************************************************************\
 \C API - Function bodies
\*****************************************************************************/
XLONG SamArafsOpen(XCHAR *path, XLONG flags,XI64 *pfilesize, XLONG* fileHandle );
XLONG SamArafsClose(XLONG fd);
XLONG SamArafsWrite(XLONG fd,  XCHAR * buffer, XLONG length_bytes,XLONG * bytes_write);
XLONG SamArafsRead(XLONG fd,XCHAR * buffer, XLONG length_bytes,XLONG * bytes_read);
XLONG SamArafsSeek(XLONG fd, XI64 *offset,XLONG seek_mode,XI64 * new_offset);
XLONG SamArafsRename(XCHAR *filename, XCHAR *newfile);
XLONG SamArafsDelete(XCHAR *filename);
XLONG SamArafsMkdir(XCHAR *path);
XLONG SamArafsRmdir(XCHAR *path);
XLONG SamArafsIsdir(  XCHAR * dir_path, XBOOL *is_dir);
XLONG SamArafsGetSize(XLONG fd, XI64 *size);
XLONG SamArafsGetDirSize(XCHAR *DirectoryPath,XI64 *DirSize);
XLONG SamArafsSetOffset( XLONG OpenMode);
XLONG SamArafsStat( XCHAR * path, SAMXTVFSFileStatus * fileStat);
XLONG AraToSamStatus( XLONG araStatus);
XLONG SamArafsNotSupported(void *arg,...);

#endif


