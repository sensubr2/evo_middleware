/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Coding standards H file template

  ===========================================================================
  VSS file:    $Workfile: xtvfs_iinode.h $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef _XTVFS_IINODE_H_
#define _XTVFS_IINODE_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <linux/kernel.h>
#include "xtvfs_config.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* casting to unsigned long is OK since sector in directory is smaller than unsigned long  cf. WPDS 3TB */
#define INODE(sector, num)		((num << 28) |(unsigned long)sector) 
#define SECTOR(inode)			(inode & 0x0FFFFFFF) 
#define NUM(inode)				(inode >> 28) 
#define OFFSET_NOT_IMPORTANT	0xFFFFFFFFUL

struct xtvfs_inode_info {
	int              i_bstream;
	char             i_name[16];
	struct file*     i_pfile_array[STR_MAX_LINKED];
	struct list_head new_clusters_list;
	loff_t			 i_current_size;
};

struct xtvfs_inode {
  struct xtvfs_inode_info XtvfsInodeInfo;  /* fs-private stuff */
  struct inode            vfs_inode;
};

struct new_cluster_stat {
	struct list_head list_ptr;
	unsigned long long bmp;
	unsigned long cluster;   /* cluster number for lookup */
};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
struct file * InodeFindFile(struct inode *pinode, int b_write, unsigned long blockStart);
int InodeDeleteFile(struct inode *pinode, struct file *pfile);
int InodeAddFile(struct inode *pinode, struct file *pfile);
void XtvfsInodeUpdateSizeInFiles(struct inode *pinode);

void XtvfsInodeLock(struct inode* pinode);
void XtvfsInodeUnLock(struct inode* pinode);
struct inode *MyIget(struct super_block *sb, unsigned long ino, char* fullPath);


static inline struct xtvfs_inode *InodeGetXtvfsInode(struct inode *inode)
{
  return list_entry(inode, struct xtvfs_inode, vfs_inode);
}

static inline struct xtvfs_inode_info *InodeGetXtvfsInfo(struct inode *inode)
{
  struct xtvfs_inode *pxinode = InodeGetXtvfsInode(inode);
  if(pxinode)
	return &(pxinode->XtvfsInodeInfo);
  printk("\n InodeGetXtvfsInfo: pxinode = 0 !!!!!, inode = 0x%p ", inode); 
  return NULL;
}


int NewCluster_TestBlock(struct inode *pinode, unsigned long block, int clear);
struct new_cluster_stat * NewCluster_Find(struct xtvfs_inode_info* pinfo, unsigned long cluster);
void NewCluster_AddClusters(struct inode *pinode,unsigned long block,unsigned long numsectors);
void NewCluster_BuildFromExist(struct inode* pinode);
void NewCluster_FindRemoveAll(struct inode *pinode);
void NewCluster_AdjustList(struct inode *pinode);

void NewCluster_Print(struct inode *pinode);

#endif  /* _XTVFS_IINODE_H_ */
