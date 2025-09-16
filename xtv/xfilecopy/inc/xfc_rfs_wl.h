/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: A wrapper to calls to RFS api.

\*****************************************************************************/

#ifndef _XFC_RFS_WL_H
#define _XFC_RFS_WL_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PKGFUNC XFC_STATUS XFC_RFSCreateFolder(XUCHAR *rfs_folder);
PKGFUNC XFC_STATUS XFC_RFSOpenFolder(XUCHAR *rfs_folder, FILE_OPEN_MODE mode, RFS_DIR *dirp);
PKGFUNC XFC_STATUS XFC_RFSCloseFolder(RFS_DIR *dirp);
PKGFUNC XFC_STATUS XFC_RFSGetFilesList(RFS_DIR *dirp, FILE_DATA *files_list, XI64 *total_size, int *file_count);
//PKGFUNC XFC_STATUS XFC_RFSGetFilesList(XUCHAR *RFS_folder, FILE_DATA *files_list, XI64 *total_size, int *file_count);
PKGFUNC XFC_STATUS XFC_RFSOpenFile(XUCHAR *rfs_file, FILE_OPEN_MODE mode, rfsFile	*rfs_file_handle);
PKGFUNC XFC_STATUS XFC_RFSCloseFile(rfsFile	rfs_file_handle);
PKGFUNC XFC_STATUS XFC_RFSReadBuffer(rfsFile rfs_file_handle, char *buf, int buf_size, int *bytes_read);
PKGFUNC XFC_STATUS XFC_RFSWriteBuffer(rfsFile rfs_file_handle, char *buf, int buf_size, int *bytes_written);

#endif /*_XFC_RFS_WL_H*/
