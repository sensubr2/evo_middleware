/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shimflash.h
*  Author              :  
*  Originated          :  
*
*  Description         :  header  file for HDI flash
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:    Jul 24 2006 14:13:56  $
*
****************************************************************************/
/*CQ=>ULive00762867:API's for creation and deletion of directories in flash-v1.47*/
/*CQ=>ULive01274936 - Support in SHIM for getting the number of files and file list from flash v2.93*/


#ifndef  _SHIMFLASH_H
#define _SHIMFLASH_H

/*******SHIM  JFFS ERROR ********/

#define  HDI_FFS_ERR_FLASH_FAILED           16
#define  HDI_FFS_ERR_FILE_NOT_FOUND         17
#define  HDI_FFS_ERR_OUT_OF_SPACE           18
#define  HDI_FFS_ERR_FILE_EXISTS            19
#define  HDI_FFS_ERR_PARAMETER              20
#define  HDI_FFS_ERR_END_OF_FILE            21

/*******SHIM  JFFS ERROR FOR DIRECTORY CREATION ********/
#define HDI_FFS_ERR_DIR_CREATE_PATH_EXISTS      27  /*pathname already exists (not necessarily as a directory)*/
#define HDI_FFS_ERR_DIR_CREATE_NO_PERMISSION    28  /*The parent directory does not allow write permission to the process*/
#define HDI_FFS_ERR_DIR_CREATE_PATH_NOT_FOUND   29  /*A directory component in pathname does not exist or is a dangling symbolic link*/
#define HDI_FFS_ERR_DIR_CREATE_OUT_OF_SPACE     30  /*The device containing pathname has no room for the new directory.*/
#define HDI_FFS_ERR_DIR_CREATE_FAILED           31  /*for all other return values*/

/*******SHIM  JFFS ERROR FOR DIRECTORY DELETION ********/
#define HDI_FFS_ERR_DIR_DELETE_NOT_DIRECTORY    32  /*pathname, or a component used as a directory in pathname, is not, in fact, a directory*/
#define HDI_FFS_ERR_DIR_DELETE_NO_PERMISSION    33  /*The filesystem containing pathname does not support the removal of directories */
#define HDI_FFS_ERR_DIR_DELETE_PATH_NOT_FOUND   34  /*A directory component in pathname does not exist or is a dangling symbolic link*/
#define HDI_FFS_ERR_DIR_DELETE_DIR_BUSY         35  /*pathname is currently in use by the system or some process that prevents its removal */
#define HDI_FFS_ERR_DIR_DELETE_NOT_EMPTY        36  /*directory to be deleted is not empty*/
#define HDI_FFS_ERR_DIR_DELETE_FAILED           37  /*for all other return values*/

/*File name length*/
#define FFS_MAX_NAME_LENGTH 255

typedef enum tagSHIMFileType
{
  HDISHIM_TYPE_INVALID,/*Invalid file type*/
  HDISHIM_TYPE_FILE,/*Item is an file*/
  HDISHIM_TYPE_DIRECTORY /*Item is an directory*/
}HDISHIM_FILE_TYPE;

typedef  struct tagSHIMFileInfo
{
  HDISHIM_FILE_TYPE type;/*Type of the item*/
  char name[FFS_MAX_NAME_LENGTH];/*Length of the item*/
}HDISHIM_FILE_INFO;

/***********************************************
HDISHIM JFFS Flash  function declarations
*************************************************/

extern HDI_STATUS HDISHIM_FlashFileOpen(const UBYTE *filename,
                                                int open_mode,
                                                const BOOLEAN create,
                                                ULONG *file_id,
                                                const ULONG perm);

extern HDI_STATUS HDISHIM_FlashFileClose(const ULONG file_id);

extern  HDI_STATUS HDISHIM_FlashFileWrite(const ULONG file_id,
                                                const ULONG offset,
                                                const UBYTE *data,
                                                const ULONG length,
                                                int whence);



extern HDI_STATUS HDISHIM_FlashFileRead(const ULONG file_id,
                                                const ULONG offset,
                                                UBYTE *data,
                                                ULONG * length,
                                                int whence);



extern HDI_STATUS HDISHIM_FlashFileDelete(const UBYTE *filename);

extern HDI_STATUS HDISHIM_FlashFileGetSize(const ULONG file_id, ULONG *file_size);

extern HDI_STATUS HDISHIM_FlashCreateDirectory(char* pathname, int perm);
extern HDI_STATUS HDISHIM_FlashDeleteDirectory(char* pathname);   
HDI_STATUS HDISHIM_FlashGetNoOfFiles( char* dirpath,ULONG *no_of_files );
HDI_STATUS HDISHIM_FlashGetFiles( char* dirpath, HDISHIM_FILE_INFO *filelist,ULONG no_of_instances);

#endif



