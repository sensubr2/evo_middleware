/*****************************************************************************
*  Copyright (c) 2007  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  JFFS2
*  File Name           :  jffs.h
*  Author                  :  Vinita K
*  Originated          :  10/12/2007
*
*  Description         :  Header file for the functions related to JFFS2
*

*  -------------------------------------------------------
Revision:   1.0  $$Author:   vinita K  $$Date:  10th  Dec  2007
*
******************************************************************************/

#ifdef JFFS_USED
#ifndef JFFS_H_INCLUDED
#define JFFS_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

extern FFS_ERROR JFFS_Open(const UBYTE *filename,OPEN_MODE open_mode,const ULONG file_size,
                             const BOOLEAN create,  ULONG *file_id);
extern FFS_ERROR JFFS_Close(const ULONG file_id);

extern FFS_ERROR JFFS_Write(const ULONG file_id, const ULONG offset,
                           const UBYTE *data, const ULONG length, SHORT whence);

extern FFS_ERROR JFFS_Read(const ULONG file_id, const ULONG offset,
                          UBYTE *data,  ULONG * length);

extern FFS_ERROR JFFS_Delete(const UBYTE *filename);

extern FFS_ERROR JFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id,
                                 ULONG *file_size);

extern FFS_ERROR JFFS_GetFileSize(const ULONG file_id, ULONG *file_size);

extern FFS_ERROR JFFS_CreateDirectory(UBYTE *dir_name);

extern FFS_ERROR JFFS_GetActiveFileNames( UBYTE *dir_name, FFS_ACTIVE_FILES_INFO *ffs_active_file_info);

extern FFS_ERROR JFFS_GetNoOfActiveFiles( UBYTE *dir_name, ULONG *no_of_active_files);


#ifdef __cplusplus
};
#endif

#endif /* JFFS_H_INCLUDED */

#endif /*JFFS_USED*/


