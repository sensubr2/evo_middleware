/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Coding standards H file template

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef _XTVFS_ISUPERBLOCK_H_
#define _XTVFS_ISUPERBLOCK_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
struct super_block * xtvfs_read_super(struct super_block *sb, void *data, int silent);
/*!<
  \Description: Reads superblock from disk and fills super_block structure
  \Parameters: 
      \- sb : in/out, pointer to superblock structure. On entry fields defined are: s_dev - device number   
      \- data :mount options 
      \- silent : if not equal to 0, don't output debug/error messages via printk. 
  \Returns: 
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/ 
/*!< 
  \Description: Fills the fields of the inode object whose address is passed as 
	the parameter from the data on disk. pinode-> i_ino identifies the specific  
	file system inode on the disk to be read.   
  \Parameters:  
      \- pinode in/out: inode to be filled 
	  \- fullPath :in: full path to file (only for XtvfsInodeRead) 
\*---------------------------------------------------------------------------*/ 

void XtvfsInodeRead(struct inode *pinode, char* fullPath);

int XtvfsWriteInodeNoLock(struct inode *pinode);

#endif  /* _XTVFS_ISUPERBLOCK_H_ */
