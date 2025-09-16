/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 
 
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <linux/fs.h>
#include <linux/dcache.h>
#include <linux/version.h>

/* project include files */
#include "xtvfs.h"
#include "xtvfs_iinode.h"
#include "xtvfs_cma_wrap.h"
#include "bda.h"
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Constants 
\*****************************************************************************/ 
XDEBUG_DEFINE_FILE("xtvfs_cma_wrap.c",XFS) 

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
int NameFromDentry(struct dentry* pdentry, char* name, int maxsize)
/*!<
  \Description: build full name by dentry pdentry
  \Parameters: 
      \- pdentry: in : dentry to use for name 
      \- name	: out: resulting name
	  \- maxsize: in : size of buffer, allocated for name
  \Returns: name lenght (\0 including) on succeess, 0 on error 
\*---------------------------------------------------------------------------*/ 
{
	int	level, sbno, n = 2;
	struct dentry* dentry_back_path[XTVFS_MAX_HIERARCHY_LEVEL];
	struct dentry* pcurrent_dentry = pdentry;

	#ifdef DEBUG
	printk("\n NameFromDentry:d_name = %s d_iname = %s",
	       pdentry->d_name.name, pdentry->d_iname );
	#endif/* DEBUG*/
	sbno = BDAGetIndexBySb(pdentry->d_sb);
	if(sbno < 0){
			printk("\n NameFromDentry: Superblock not found, pdentry = %p !!!!!", pdentry);
			return 0;
	}
	strcpy(name, "A:");
	name[0] += sbno;	

	/* build back path excluding root; if pdentry is root, exit with level = -1 */
	for(level = 0; level < XTVFS_MAX_HIERARCHY_LEVEL; level++) {
		if(0 == pcurrent_dentry) {	/* bug !!! */
			printk("\n NameFromDentry: level = %d, pcurrent_dentry = 0x%p !!!!!", level, pcurrent_dentry);
			return 0;
		}
		if((0 != pcurrent_dentry->d_inode) && (0 == pcurrent_dentry->d_inode->i_ino)) {	/* root*/
			level--;
			break;
		}
		dentry_back_path[level] = pcurrent_dentry;
		n += pcurrent_dentry->d_name.len;
		if(n > maxsize) {
			break;
		}
		pcurrent_dentry = pcurrent_dentry->d_parent;
	}
	if ((level >= XTVFS_MAX_HIERARCHY_LEVEL) || (n > maxsize)) {		/* error */
		printk("\n NameFromDentry: level = %d >= XTVFS_MAX_HIERARCHY_LEVEL = %d or n = %d > maxsize = %d \n partial path:",
		       level, XTVFS_MAX_HIERARCHY_LEVEL, n, maxsize);
		level--;
		while ( level >= 0 ) {
			printk(" %s", dentry_back_path[level--]->d_name.name);
		}
	} else {		/* write path to name */
		n = level;
		for (;level >= 0; level--) {
			strcat(name, "\\" );
			strncat(name, dentry_back_path[level]->d_name.name, dentry_back_path[level]->d_name.len);
		}
	}

	#ifdef DEBUG
	printk("\n NameFromDentry: %s, n = %d", name, n);
	#endif/* DEBUG*/

	return strlen(name) ;
}

/*---------------------------------------------------------------------------*/
int NameFromInode(struct inode *pinode, char* name, int bdir, int maxsize)
/*!<
  \Description: build full name by file or directory inode 
  \Attention!!! only one level structure: file or directory should be in the root !!!
					Full solution difficult to suggest.Try to use not name but DROBJ*
  \Parameters: 
      \- pinode :in: inode of file or directory
      \- bdir : in: if !=0 make dir name (add \) 
      \- name : out : result
 	  \- maxsize: in : size of buffer, allocated for name
 \Returns: name lenght (\0 including) on succeess, 0 on error 
*/ 
{
	int n, sbno;
	struct xtvfs_inode_info* pinfo;

	sbno = BDAGetIndexBySb(pinode->i_sb);
	if(sbno < 0){
			printk("\n NameFromInode: Superblock not found, pinode = %p !!!!!", pinode);
			return 0;
	}
	strcpy(name, "A:\\");
	name[0] += sbno;	
/*check if it is a root*/
	if(pinode->i_ino) {
		pinfo = InodeGetXtvfsInfo(pinode);
		strncat(name, &pinfo->i_name[0], 16);
		if(bdir) {
			strcat(name, "\\");
		}
	}
	n = strlen(name);
	return n;
}

/*---------------------------------------------------------------------------*/
int BuildName(struct inode *pdir, struct dentry *pdentry, char* name, int maxSize)
/*!<
  \Description: build full name by directory pdir and file name pdentry
  \Parameters: 
      \- pdir :in: directory 
      \- pdentry :in: file 
      \- name :out: result
	  \- maxSize: in : name buffer allocated size
	returns: name lenght on success, 0 on error
\*---------------------------------------------------------------------------*/ 
{
	int	n;

	#ifdef DEBUG
	printk("\n BuildName start name: %s, len = %d", pdentry->d_name.name, pdentry->d_name.len );
	#endif/* DEBUG*/

	n = NameFromDentry(pdentry, name, maxSize);

	#ifdef DEBUG
	printk("\n BuildName: %s", name);
	#endif/* DEBUG*/

	return n + pdentry->d_name.len;
}

/*---------------------------------------------------------------------------*/
int FileNameIsStream(const char *pname, int len)
/*!<
  \Description: Checks, if name has extension .STR or .str
  \Parameters: 
      \- pname	: in : name
      \- len	: in : lenght of name
  \Returns: 1, if name has extension .STR or .str
			0 othewice
\*---------------------------------------------------------------------------*/ 
{
	if(len > 4) {
		unsigned char const * ext = &pname[len - 4];
		if(!strncmp(ext, ".str", 4) || !strncmp(ext, ".STR", 4)) {
			return 1;
		}
	}
	return 0;
}


/*---------------------------------------------------------------------------*/
int FileIsStream(struct dentry *pdentry)
/*!<
  \Description: Checks, if the file name has extension .STR or .str
  \Parameters: 
      \- pdentry :in : file dentry 
  \Returns: 1, if the file name has extension .STR or .str
			0 othewice
\*---------------------------------------------------------------------------*/ 
{
	return FileNameIsStream((char *)pdentry->d_name.name, pdentry->d_name.len);
}

