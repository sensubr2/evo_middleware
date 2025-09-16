/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: A wrapper to calls to XTVFS api.

\*****************************************************************************/

#ifndef _XFC_XTVFS_WL_H
#define _XFC_XTVFS_WL_H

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

PKGFUNC XFC_STATUS XFC_XTVFSCreateFolder(XUCHAR *xtvfs_folder);
//PKGFUNC XFC_STATUS XFC_XTVFSOpenFolder(XUCHAR *xtvfs_folder, FILE_OPEN_MODE mode);
//PKGFUNC XFC_STATUS XFC_XTVFSCloseFolder(XUCHAR *xtvfs_folder);
PKGFUNC XFC_STATUS XFC_XTVFSGetFilesList(XUCHAR *xtvfs_folder, FILE_DATA *files_list, XI64 *total_size, int *file_count);
PKGFUNC XFC_STATUS XFC_XTVFSOpenFile(XUCHAR *xtvfs_file, FILE_OPEN_MODE mode, xtvfsFile	*xtvfs_file_handle);
PKGFUNC XFC_STATUS XFC_XTVFSCloseFile(xtvfsFile	xtvfs_file_handle);
PKGFUNC XFC_STATUS XFC_XTVFSReadBuffer(xtvfsFile xtvfs_file_handle, char *buf, int buf_size, int *bytes_read);
PKGFUNC XFC_STATUS XFC_XTVFSWriteBuffer(xtvfsFile xtvfs_file_handle, char *buf, int buf_size, int *bytes_written);

#endif /*_XFC_XTVFS_WL_H*/
