/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: inode_operations implementation
 
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <linux/fs.h>
#include <linux/dcache.h>
#include <linux/sched.h>
#include <linux/list.h>
#include <linux/slab.h>
#include <asm/current.h>
#include <asm/atomic.h>
#include <linux/version.h>

/* project include files */
#include "xtvfs.h"
#define stat _stat
#include "xtvdisk.h"
#undef stat
#include "xtvfs_ifile.h"
#include "xtvfs_cma_wrap.h"
#include "xtvfs_iinode.h"
#include "xtvfs_ioctl.h"
#include "xtvfs_Isuperblock.h"
#include "xi64ll.h"
#include "internalapi.h"
#include "xtvfs_xdebug.h"

#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,39)
#include <linux/smp_lock.h>
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfs_iinode.c",XFS)

typedef enum dir_or_file
{
	FILE = 0,	
	DIR = 1		
} DIR_OR_FILE ;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int xtvfs_create(struct inode *pdir, struct dentry *pdentry,
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,1,0)
						umode_t
#else
						int
#endif
						mode,
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,6,0)
						bool isEXCL );
#else
						struct nameidata *nd );
#endif
static struct dentry * xtvfs_lookup(struct inode *pdir, struct dentry *pdentry,
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,6,0)
						unsigned int flags);
#else
						struct nameidata *nd );
#endif
static int xtvfs_unlink(struct inode *pdir, struct dentry *pdentry);
static int xtvfs_mkdir(struct inode *pdir, struct dentry *pdentry, 
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,1,0)
						umode_t
#else
						int
#endif
					   mode);
static int xtvfs_rmdir(struct inode *pdir, struct dentry *pdentry);
static int xtvfs_rename(struct inode * old_dir, struct dentry * old_dentry,
                        struct inode * new_dir, struct dentry  *new_dentry);
static void xtvfs_set_size(struct inode *pinode);

#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36)
static void xtvfs_truncate(struct inode *pinode);
#else
static int xtvfs_setattr(struct dentry *dentry, struct iattr *iattr);
#endif


static void InvalidateFileCache(struct xtvfs_inode_info *pinfo);
/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const int g_StreamAllocationUnit;
extern struct address_space_operations xtvfs_aops;
struct inode_operations xtvfs_inode_operations = {
        create:
            xtvfs_create,
        lookup:
            xtvfs_lookup,
        unlink:
            xtvfs_unlink,
        mkdir:
            xtvfs_mkdir,
        rmdir:
            xtvfs_rmdir,
        rename:
            xtvfs_rename,
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36)
        truncate:
		    xtvfs_truncate,
#else
        setattr:
		    xtvfs_setattr,
#endif
#if 0 //the first parameter - inode, not file (LINUX_VERSION_CODE > KERNEL_VERSION(2,6,18)) && (LINUX_VERSION_CODE < KERNEL_VERSION(2,6,38))
        fallocate:
           	xtvfs_fallocate
#endif
        };

extern struct file_operations xtvfs_dir_operations;
#ifdef XTVFS_PROC_FEATURE
static int s_inodeFindFileHandle = 0;
static int s_inodeFindFileRate = 0;
#endif /* ifdef XTVFS_PROC_FEATURE*/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
static unsigned long InodeFromName(char * name)
/*!<
  \Description: finds Inode number by file Name
  \Parameters: 
      \- name :in: full path
  \Returns: Inode number on succeess, 0 on error
\*---------------------------------------------------------------------------*/ 
{
    XTVFSSTATUS			stat;
    xtvfsStatusObject	statobj;
    DROBJ				*pobj;
    unsigned long		ino;			/* inode block number*/

    stat = XTVFS_GFirst(&statobj, name);
    if(stat)
        return 0;
    pobj =(DROBJ*) (statobj.private_pobj);
    ino = INODE(pobj->blkinfo.my_block, pobj->blkinfo.my_index);
    XTVFS_GDone(&statobj);
    return ino;
}


/*---------------------------------------------------------------------------*/
static int InodeNew(struct super_block *s, struct inode** inode)
/*!<
  \Description: Allocates new LINUX inode
  \Parameters: 
      \- s : in: super_block
      \- inode : out - allocated inode
  \Returns: 
	0 on success, -error on error
\*---------------------------------------------------------------------------*/ 
{
    *inode = new_inode(s);
    if(!*inode) {
        printk("\n InodeNew:new_inode failed!!!");
        return -ENOSPC;
    }
    atomic_inc(&((*inode)->i_count));
    return 0;
}

/* new file or directory inode initialisation */
static void InodeInit(
	struct inode *pdir,  	/* in, the parent directory inode */
	struct inode *inode, 	/* in, the file or directory inode */
	int ino, 			 	/* in, the file or directory inode number */
	DIR_OR_FILE dirOrFile	/* in, is it file or directory */
	)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,29)
		inode->i_uid = current->cred->fsuid;
		inode->i_gid = (pdir->i_mode & S_ISGID) ? pdir->i_gid : current->cred->fsgid;
#else
		inode->i_uid = current->fsuid;
		inode->i_gid = (pdir->i_mode & S_ISGID) ? pdir->i_gid : current->fsgid;
#endif
		inode->i_mtime = inode->i_atime = inode->i_ctime = CURRENT_TIME;
		inode->i_blocks = 0;
		inode->i_ino =	ino;
		inode->i_op = &xtvfs_inode_operations;
		inode->i_mapping->a_ops = &xtvfs_aops;
		inode->i_mode = S_IRWXUGO;		   /*all can all */
		if(dirOrFile == DIR){
			inode->i_mode |= S_IFDIR;
			inode->i_fop = &xtvfs_dir_operations;
		} else {
			inode->i_mode |= S_IFREG;	/* regular file */
			inode->i_fop = &xtvfs_file_operations;
			i_size_write(inode, 0);
		}
		insert_inode_hash(inode);
}

/*
create is called when the VFS wants to create a file with the given name (in the dentry)
in the given directory. The VFS will have already checked that the name doesn't exist, 
and the dentry passed will be a negative dentry meaning that the inode pointer will be NULL. 
 
Create should, if successful, get a new empty inode from the cache with get_empty_inode, 
fill in the fields and insert it into the hash table with insert_inode_hash, mark it dirty
with mark_inode_dirty, and instantiate it into the dcache with d_instantiate. 
 
The mode argument contains the mode of the file which should indicate that it is S_IFREG 
and specify the required permission bits. 
*/
/*---------------------------------------------------------------------------*/
static int xtvfs_create(struct inode *pdir, struct dentry *pdentry, 
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,1,0)
						umode_t
#else				
						int 
#endif
						mode,
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,6,0)
						bool isEXCL )
#else
						struct nameidata *nd )
#endif
/*!<
  \Description: 
 Creates a new disk file associated with a dentry object. 
 \Parameters: 
      \- pdir	 : in : directory, where the file should be created
      \- pdentry : in : dentry with file name.
      \- mode	 : in : mode to open
	  \- isEXCL, nd		 : in : Not used
  \Returns: 0 on success, -error on error
\*---------------------------------------------------------------------------*/ 
{
    XTVFSSTATUS					stat = 0;
    char						name[EMAXPATH];
    struct inode *				inode;
    struct super_block *		s = pdir->i_sb;
    unsigned long				ino;			/* inode block number*/
    xtvfsFile					handle;
    xtvfsMode					xtvfs_mode = 0;
    struct xtvfs_inode_info*	pinfo;
    unsigned long				blksize;
    Nboolean                        b_dir;
    int                             ret;

    #ifdef DEBUG
    printk("\n xtvfs_create: %s", pdentry->d_name.name);
    #endif/* DEBUG*/

    if(!BuildName(pdir, pdentry, &name[0], EMAXPATH)) {
        printk("\n xtvfs_create:BuildName failed, stat = 0x%x!!!", stat);
        return -EFAULT;
    }
    #ifdef DEBUG
    printk("\n xtvfs_create:full name %s", name);
    #endif/* DEBUG*/
/*check, if file exists*/
    stat = XFS_IsDir(&name[0], &b_dir);
    if(!stat) {                                   /*old file, could be, if created not from LINUX, for example .EXT*/
        #ifdef DEBUG
        printk("\n xtvfs_create: old file");
        #endif/* DEBUG*/

        if(b_dir) {
            printk("\n xtvfs_create: directory !!!");
            return -EFAULT;
        }
        ino = InodeFromName(&name[0]);

        if (!ino) {
            printk("\n xtvfs_create:InodeFromName failed!!!");
            return 0;
        }
/*	should update the dentry using d_add if it does. This involves finding and loading the inode.*/
        LOCK_KERNEL_IF_NEED
        inode = MyIget(pdir->i_sb, ino, name);
    } else {                                         /*new file*/
        xtvfs_mode = XFS_MODE_RDWR | XFS_MODE_CREATE;
        if(FileIsStream(pdentry)) {
            xtvfs_mode |= XFS_MODE_VFS | XFS_MODE_LOOPING;
        }
        blksize = 4 * 1024;
        stat = XFS_Open(&name[0], xtvfs_mode, 0, &handle);
        if(stat) {
            printk("\n xtvfs_create:XFS_Open failed, stat = 0x%x!!!", stat);
            return -EFAULT;
        }
        XTVFS_Close(handle);
        ino = InodeFromName(&name[0]);
        if(!ino) {
            printk("\n xtvfs_create:InodeFromName failed!!!");
            return -EFAULT;
        }
        LOCK_KERNEL_IF_NEED
        ret = InodeNew(s, &inode);
        if(ret) {
            printk("\n xtvfs_create:InodeNew failed!!!");
            UNLOCK_KERNEL_IF_NEED
            return ret;
        }
		InodeInit(pdir, inode, ino, FILE);
        pinfo = InodeGetXtvfsInfo(inode);
        strncpy(&pinfo->i_name[0], pdentry->d_name.name, 16);
        pinfo->i_bstream = !!(xtvfs_mode & XFS_MODE_VFS);
        if(pinfo->i_bstream) {
            #ifndef NO_ADR_SPACE
            inode->i_fop = &xtvfs_stream_file_operations;
            if(inode->i_mapping)
                inode->i_mapping->a_ops = &xtvfs_aops;
            else
                printk("\nxtvfs_create :pinode->i_mapping  = 0");
            #endif/* NO_ADR_SPACE*/

        }
		pinfo->i_current_size = 0;
        memset(pinfo->i_pfile_array, 0, sizeof(pinfo->i_pfile_array));
	INIT_LIST_HEAD(&(pinfo->new_clusters_list));
#ifdef DEBUG_NEW_BUF
    printk("\n" KERN_ERR "xtvfs_create: inode=0x%p, name=%s",inode, pdentry->d_name.name);
	NewCluster_Print(inode);
#endif
    }
    mark_inode_dirty(inode);
    d_instantiate(pdentry, inode);
    iput(inode);
    UNLOCK_KERNEL_IF_NEED
    #ifdef DEBUG
    printk("\n xtvfs_create: OK, inode = 0x%p mode = o%o ", inode, inode->i_mode);
    #endif/* DEBUG*/

    return 0;
}


/*---------------------------------------------------------------------------*/
struct inode *MyIget(struct super_block *sb, unsigned long ino, char* fullPath)
/*!<
  \Description: Linux kernel iget function, modified to transfer fullPath to
					XtvfsInodeRead. 
  \Parameters: 
      \- sb : in : superblock
      \- ino : in : file inode number
      \- fullPath : in : file full path
  \Returns: file inode
\*---------------------------------------------------------------------------*/
{
    struct inode *inode = iget_locked(sb, ino);
    
    if (inode && (inode->i_state & I_NEW)) {
            XtvfsInodeRead(inode, fullPath);
            unlock_new_inode(inode);
    }
    return inode;
}

/*
lookup should check if that name (given by the dentry) exists in the directory (given by the inode) 
and should update the dentry using d_add if it does. This involves finding and loading the inode. 
 
If the lookup failed to find anything, this is indicated by returning a negative dentry, with an 
inode pointer of NULL. 
 
As well as returning an error or NULL, indicating that the dentry was correctly updated, lookup 
can return an alternate dentry, in which case the passed dentry will be released. I don't know 
if this possibility is actually used. 
*/
/*---------------------------------------------------------------------------*/
static struct dentry * xtvfs_lookup(struct inode *pdir, struct dentry *pdentry,
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,6,0)
						unsigned int flags)
#else
						struct nameidata *nd )
#endif
            /*!<
              \Description: Searches a directory for the file 
              \Parameters: 
                  \- pdir	 : in : directory to search
                  \- pdentry : in : file to search for
            	  \- flags, nd		 : in : not used
              \Returns: 0 on succeess, ERR_PTR with error on failure.
            \*---------------------------------------------------------------------------*/ 
{
    char						name[EMAXPATH];
    unsigned long				ino;			/* inode block number*/
    struct inode *				inode = 0;
    struct xtvfs_inode_info*	pinfo;

    #ifdef DEBUG
    printk("\n xtvfs_lookup: %s", pdentry->d_name.name);
    #endif/* DEBUG*/

    if(!BuildName(pdir, pdentry, &name[0], EMAXPATH)) {
        printk("\n xtvfs_lookup:BuildName failed !!!");
        return 0;
    }
	/* use XTVFS to find the file "name" */
    ino = InodeFromName(&name[0]);
	/*	should update the dentry using d_add if succeed. 
	  This involves finding and loading the inode.
	  If file is not found leave inode=0 
	*/
    if (ino) {
		inode = MyIget(pdir->i_sb, ino, name);
		if (!inode) {
			printk("\n xtvfs_lookup:iget failed, fail %s!!!", name);
			return ERR_PTR(-EACCES);
		}
		pinfo = InodeGetXtvfsInfo(inode);
#ifdef DEBUG
		if(strncmp(&pinfo->i_name[0], pdentry->d_name.name, 16)) {
			printk("\n xtvfs_lookup: inode = 0x%p i_name = %s != d_name = %s !!!!!", inode,
				   &pinfo->i_name[0], pdentry->d_name.name);
		}
		printk("\n xtvfs_lookup: OK, inode = 0x%p mode = o%o ", inode, inode->i_mode);
#endif/* DEBUG*/
    }
    /* like in ext3. Dumping core to xtvfs filesystem needs file name to be 
		in hash in any case (if file was not found as well) */
    return d_splice_alias(inode, pdentry);
}

/*
link should remove the name refered to by the dentry from the directory referred 
to by the inode. It should delete the dentry on success.(SZ: probably not) 
*/
/*---------------------------------------------------------------------------*/
static int xtvfs_unlink(struct inode *pdir, struct dentry *pdentry)
/*!<
  \Description: Removes the file 
 
  \Parameters: 
      \- pdir : in :  directory, where from to remove
      \- pden : in : dentry with file to be removed 
  \Returns: 0 on success -error code on error 
\*---------------------------------------------------------------------------*/ 
{
    XTVFSSTATUS			stat = 0;
    char				name[EMAXPATH] = "\\";
    struct inode *		inode;

    #ifdef DEBUG
    printk("\n xtvfs_unlink: %s", pdentry->d_name.name);
    #endif/* DEBUG*/

    if(!BuildName(pdir, pdentry, &name[0], EMAXPATH)) {
        printk("\n xtvfs_unlink: BuildName failed, stat = 0x%x!!!", stat);
        return -EFAULT;
    }
    stat = XTVFS_Delete(&name[0]);
    if(stat) {
#ifdef DEBUG
        printk("\n xtvfs_unlink:XTVFS_Delete  failed, stat = 0x%x!!!", stat);
#endif
        return -EBUSY;
    } else {
		LOCK_KERNEL_IF_NEED
		inode = pdentry->d_inode;
		pdir->i_ctime = pdir->i_mtime = CURRENT_TIME;
		mark_inode_dirty(pdir);
		inode->i_ctime = pdir->i_ctime;
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,19)
		inode_dec_link_count(inode);
#else
		inode->i_nlink--;	/* prohibited in kernel 3....*/
		mark_inode_dirty(inode);
#endif		
		UNLOCK_KERNEL_IF_NEED
#ifdef DEBUG
		printk("\n xtvfs_unlink: OK");
#endif/* DEBUG*/
    } 
    return 0;
}

/*---------------------------------------------------------------------------*/
static int xtvfs_mkdir(struct inode *pdir, struct dentry *pdentry, 
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,1,0)
						umode_t
#else
						int
#endif
					   mode)
/*!<
  \Description: Create a directory with the given parent, name, and mode.
  \Parameters: 
      \- pdir : in		:  directory, were to create subdir 
      \- pden : in/out  : In: name field  - subdirectory name; out: inode - created inode 
      \- mode : in		: creation mode  
  \Returns: 0 on success, -error code on failure
\*---------------------------------------------------------------------------*/ 
{
    XTVFSSTATUS					stat;
    char						name[EMAXPATH] = "\\";
    struct super_block			*sb;
    unsigned long				ino;
    struct inode *				inode;
    struct xtvfs_inode_info*	pinfo;
    int							ret;

    #ifdef DEBUG
    printk("\n xtvfs_mkdir: %s", pdentry->d_name.name);
    #endif/* DEBUG*/

    if(!BuildName(pdir, pdentry, &name[0], EMAXPATH)) {
        printk("\n xtvfs_mkdir: BuildName failed !!!");
        return -EFAULT;
    }
    stat = XTVFS_MkDir(&name[0]);
    if(stat) {
        printk("\n xtvfs_mkdir: XTVFS_MkDir failed, name = %s!!!", name);
        return -EFAULT;
    }
    ino = InodeFromName(&name[0]);
    if (!ino) {
        printk("\n xtvfs_mkdir: InodeFromName failed, name = %s!!!", name);
        return 0;
    }

    sb = pdir->i_sb;
    LOCK_KERNEL_IF_NEED
    ret = InodeNew(sb, &inode);
    if(ret) {
        printk("\n xtvfs_mkdir: InodeNew failed!!!");
        UNLOCK_KERNEL_IF_NEED
        return ret;
    }
    InodeInit(pdir, inode, ino, DIR);
    pinfo = InodeGetXtvfsInfo(inode);
    strncpy(&pinfo->i_name[0], pdentry->d_name.name, 16);
    pinfo->i_bstream = 0;
    mark_inode_dirty(inode);

    d_instantiate(pdentry, inode);
    iput(inode);
    UNLOCK_KERNEL_IF_NEED
    #ifdef DEBUG
    printk("\n xtvfs_mkdir: OK");
    #endif/* DEBUG*/

    return 0;
}

/*---------------------------------------------------------------------------*/
static int xtvfs_rmdir(struct inode *pdir, struct dentry *pdentry)
/*!<
  \Description: Remove the named directory (if empty) 
				and d_delete the dentry (nobody does it). 
  \Parameters: 
      \- pdir : in : the directory,  remove from;
      \- pden : in : the subdirectory, to remove;
  \Returns: 0 on success
\*---------------------------------------------------------------------------*/ 
{
    XTVFSSTATUS			stat;
    char				name[EMAXPATH] = "\\";
    unsigned long		ino;			/* inode block number*/
    struct inode *		inode;
    #ifdef DEBUG
    printk("\n xtvfs_rmdir: %s", pdentry->d_name.name);
    #endif/* DEBUG*/

    if(!BuildName(pdir, pdentry, &name[0], EMAXPATH))
        return -EFAULT;
    ino = InodeFromName(&name[0]);
    if (!ino) {
        printk("\n xtvfs_rmdir:InodeFromName failed!!!");
        return 0;
    }
    LOCK_KERNEL_IF_NEED
    inode = MyIget(pdir->i_sb, ino, name);
    if (!inode) {
        printk("\n xtvfs_lookup:iget failed!!!");
        UNLOCK_KERNEL_IF_NEED
        return (-EACCES);
    }
    #ifdef DEBUG
    printk("\n xtvfs_rmdir:Inode = 0x%p", inode);
    #endif/* DEBUG*/

    stat = XTVFS_RmDir1(&name[0]);
    if (stat == XTVFS_SUCCEED){
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,19)
		inode_dec_link_count(inode);
#else
		inode->i_nlink--;		/* prohibited in kernel 3....*/
		mark_inode_dirty(inode);
#endif		
	}
	iput(inode);
    UNLOCK_KERNEL_IF_NEED
    if(stat){
		printk("\n xtvfs_rmdir:stat = 0x%x", stat);
        return -EFAULT;
	}
    return 0;
}

/*---------------------------------------------------------------------------*/

static void xtvfs_set_size(struct inode *pinode)
/*!<
  \Description:set the size of the file 
  \Attention!!! this function uses NameFromInode for the size of not opened file (without handle), 
                    NameFromInode works only for  one level structure:
					file or directory should be in the root !!!
					Try to use not name but DROBJ*, 
           set size with handle work OK, using pfile
  \Parameters: 
      \- pinode : in: inode of the file to set size. Before invoking this method, 
					the pinode-> i_size should be set to the required new size
\*---------------------------------------------------------------------------*/ 
{
    XTVFSSTATUS			stat;
    char				name[EMAXPATH] = "\\";
    int					n, mode = XFS_MODE_RDWR;
    xtvfsFile			handle;
    XI64                xsize;
    int					b_stream;
	struct file *		pfile = 0;
	unsigned short		ftime ; 
	unsigned short		fdate ;
	struct xtvfs_inode_info	*pinfo;
	PC_FILE* 			pcfile;
	loff_t 				i_size;

	i_size = i_size_read(pinode);
	pfile = InodeFindFile(pinode, 1, OFFSET_NOT_IMPORTANT);	/* find file opened for write */
	if(!pfile){	/* files with this inode was not found - try find by name */
		#ifdef DEBUG
		printk("\n xtvfs_set_size: InodeFindFile failed: pinode = 0x%p: file not found, pfile = 0x%p !!!!!", pinode, pfile);
		#endif /* DEBUG */
		n = NameFromInode(pinode, &name[0], 0, EMAXPATH - 1);
		if(!n){
			printk("\n xtvfs_set_size:NameFromInode failed: pinode = 0x%p, mode = o%o !!!!", pinode, pinode->i_mode);
			return;
		}
		#ifdef DEBUG
		printk("\n xtvfs_set_size: name = %s, mode = o%o", name, pinode->i_mode);
		#endif/* DEBUG*/
		b_stream = FileNameIsStream(name, strlen(name));
		if(b_stream){
			mode |= XFS_MODE_VFS;
		}
		if(i_size == 0){	// open with truncate will do all we need
			mode |= XFS_MODE_TRUNCATE;
		}
		stat = XFS_Open(&name[0], mode, 0, &handle);
		if(stat){
			printk("\n xtvfs_set_size: XFS_Open failed: name = %s, mode = o%o", name, mode);
			return;
		}
		if(i_size == 0){	// open with truncate did all we need, so we could return
			XTVFS_Close(handle);;
			return;
		}	
	} else {	/* file with this inode was found - use it*/
		handle = FileGetHandle(pfile);
		if(INVALID_HANDLE == handle){
			printk("\n xtvfs_set_size: FileGetHandle failed, pfile = 0x%p !!!!!", pfile);
			return;
		}
		#ifdef DEBUG
		printk("\n xtvfs_set_size: pfile = 0x%p, mode = o%o", name, pinode->i_mode);
		#endif/* DEBUG*/
	}
	/* for data file fsize could be not updated, update it before SetSize*/
	pcfile = pc_fd2file(handle, PO_WRONLY|PO_RDWR);
	assert( pcfile ); 
	b_stream = pcfile->flag & AVFS;
	pinfo = InodeGetXtvfsInfo(pinode);
	if(!b_stream){
		loff_t2XI64(&xsize, &pinfo->i_current_size);
		SetFsize(pcfile->pobj, &xsize);
		NewCluster_AdjustList(pinode);
	}

    /* new version: size is max_offset*/
	
    loff_t2XI64(&xsize, &i_size);
    stat = XTVFS_SetSize(handle, &xsize);
	if(stat){
		printk("\n xtvfs_set_size: XTVFS_SetSize failed, stat = 0x%x, size = 0x%llu !!!!!", stat, i_size);
	} else {
		pinfo->i_current_size = i_size;

	GetModificationTime(handle, &ftime, &fdate);
	pinode->i_mtime.tv_sec = TranslateDosDate2Unix(ftime,fdate) ; 
	}
	if(!pfile){	/* we opened the file - close it */
		XTVFS_Close(handle);
	}
     InvalidateFileCache(pinfo);
    return ;
}


#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36)
/*---------------------------------------------------------------------------*/

static void xtvfs_truncate(struct inode *pinode)
/*!<
  \Description:Decrese the size of the file 
  \Parameters: 
      \- pinode : in: inode of the file to truncate.Before invoking this method, 
				the pinode-> i_size should be set to the required new size
\*---------------------------------------------------------------------------*/ 
{
    xtvfs_set_size(pinode);
}

#else
/*---------------------------------------------------------------------------*/

static int xtvfs_setattr(struct dentry *dentry, struct iattr *iattr)
/*!<
  \Description:reset inode attributes
  \Attention!!! this function is implemented for size attribute only, by calling xtvfs_set_size.
  			   truncate operation is used for ftruncate posix call but starting form 
  			   kernel 2.6.35 it is deprecated and instead we use setattr operation .
  \Parameters: 
	  \- dentry : in: dentry of the file . 
	  \- iattr    : in: the attributes to be set in the inode . 
\*---------------------------------------------------------------------------*/ 

{
	struct inode *pinode = dentry->d_inode;
	int status = 0, b_change_size;

	b_change_size = (iattr->ia_valid & ATTR_SIZE) && (iattr->ia_size != pinode->i_size);
	/* update VFS inode */
	status = simple_setattr(dentry, iattr);
	
	/* if needed change of the file size */
	if ((!status) && b_change_size) {
		mark_inode_dirty(pinode);
		xtvfs_set_size(pinode);
	}
	return status;
	
}
#endif /* LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36) */

/*---------------------------------------------------------------------------*/
static int xtvfs_rename(struct inode * old_dir, struct dentry * old_dentry,
                 struct inode * new_dir, struct dentry *new_dentry)
/*!<
  \Description: The first inode and entry refer to a directory and name that exist. 
  rename should rename the object to have the parent and name given by the second inode and dentry. 
  All generic checks, including that the new parent isn't a child of the old name, have already been done
  \Parameters: 
      \- old_dir	: in : directory, where from move
      \- old_dentry : in : dentry with name of file to move
      \- new_dir	: in : directory, where to move
      \- new_dentry : in : dentry with new name of file
  \Returns: 0 on success, -error code on error.
\*---------------------------------------------------------------------------*/ 
{
    XTVFSSTATUS			stat;
    char				old_name[EMAXPATH] = "\\";
    char				new_name[EMAXPATH] = "\\";
	struct xtvfs_inode_info* pinfo;

    if(!BuildName(old_dir, old_dentry, &old_name[0], EMAXPATH)){
		printk("\n xtvfs_rename: BuildName for failed old_dir = 0x%p, old_dentry = 0x%p!!!!!",
			old_dir, old_dentry);
        return -EFAULT;
	}
    if(!BuildName(new_dir, new_dentry, &new_name[0], EMAXPATH)){
		printk("\n xtvfs_rename: BuildName for failed new_dir = 0x%p, new_dentry = 0x%p!!!!!",
			new_dir, new_dentry);
        return -EFAULT;
	}
    #ifdef DEBUG
    printk("\n xtvfs_rename: %s -> %s", old_name, new_name);
    #endif/* DEBUG*/

    stat = XTVFS_Rename(old_name, new_name);
    if(stat){
	    printk("\n xtvfs_rename: %s -> %s failed, stat = 0x%x", old_name, new_name, stat);
        return -EFAULT;
	}

	/* update pinfo - added in CQ 1072221 */
	pinfo = InodeGetXtvfsInfo(old_dentry->d_inode);
	if(NULL == pinfo) {
        printk("\n xtvfs_rename: pinfo = 0x%p !!!!!", pinfo);
        return -EFAULT;
    }
	strncpy(&pinfo->i_name[0], new_dentry->d_name.name, 16);
	
    return 0;
}

/*---------------------------------------------------------------------------*/
int InodeAddFile(struct inode *pinode, struct file *pfile)
/*!<
  \Description: add file to inode file private array
  \Parameters: 
      \- pinode : in : inode, where to add the file 
      \- pfile	: in : file to be added to inode
  \Returns: 0 on success, other on error
\*---------------------------------------------------------------------------*/ 
{
    int i;
    struct xtvfs_inode_info* pinfo = InodeGetXtvfsInfo(pinode);
    for(i = 0; i < STR_MAX_LINKED; i++) {
        if(!pinfo->i_pfile_array[i]) {
            pinfo->i_pfile_array[i] = pfile;
            return 0;
        }
    }
    printk("\n InodeAddFile failed: no free space!!!!!");
    return 1;
}

/*---------------------------------------------------------------------------*/
int InodeDeleteFile(struct inode *pinode, struct file *pfile)
/*!<
  \Description: delete file from private inode file array
  \Parameters: 
      \- pinode : in : inode, where to delete the file 
      \- pfile	: in : file to be deleted from inode
  \Returns: 0 on success, other on error
\*---------------------------------------------------------------------------*/ 
{
    int i;
    struct xtvfs_inode_info* pinfo = InodeGetXtvfsInfo(pinode);
    for(i = 0; i < STR_MAX_LINKED; i++) {
        if(pinfo->i_pfile_array[i] == pfile) {
            pinfo->i_pfile_array[i] = 0;
            return 0;
        }
    }
#ifdef DEBUG
    printk("\n InodeDeleteFile failed: Not founf pfile = 0x%p !!!!!", pfile);
#endif
    return 1;
}

static int IsOffsetOK(struct file* pfile, unsigned long blockStart, int block_size_in_sec)
{
    int  ret = 0;
    unsigned long file_offset_start=0, file_offset_end=0, aligned_file_offset_start=0, aligned_file_offset_end=0;
	unsigned long offset_start = 0;
	if(OFFSET_NOT_IMPORTANT == blockStart){
		return 1;
	}

	/* Convert from block number to sector number */
	offset_start = blockStart * block_size_in_sec;
	ret = FileGetCurrentOffsetRange(pfile, &file_offset_start, &file_offset_end);
	/* offset_start is aligned to block size. Thus, before the comparing, we need to aligned file_offset_start & file_offset_end to block size too*/
	aligned_file_offset_start = file_offset_start / block_size_in_sec * block_size_in_sec;
	aligned_file_offset_end = (file_offset_end + (block_size_in_sec - 1)) / block_size_in_sec * block_size_in_sec;

	return ((0 == ret) && (aligned_file_offset_start <= offset_start) && (offset_start < aligned_file_offset_end)); 
}

/*---------------------------------------------------------------------------*/
void XtvfsInodeUpdateSizeInFiles(struct inode *pinode)
/*!<
  \Description: find file in private inode file array with current offset range
  \Parameters: 
      \- pinode : 
      \- b_write : in : if 1, the file should be open for write; if 0 - for read only
      \- offsetStart : in :if equal to OFFSET_NOT_IMPORTANT, ignore, else should be in the file offset range
      \- ppfile : out: found file
  \Returns: 0 on success, other on error
\*---------------------------------------------------------------------------*/ 
{
    int						i;
    struct file*			pfile;
    struct xtvfs_file_info *finfo;
    struct xtvfs_inode_info* pinfo = InodeGetXtvfsInfo(pinode);
	unsigned long           size_sectors;
	loff_t				    i_size;

	if(!pinfo){
		return;
	}
	i_size = i_size_read(pinode);
	size_sectors = i_size >> 9;
    for(i = 0; i < STR_MAX_LINKED ; i++) {
        pfile = pinfo->i_pfile_array[i];
        if(pfile) {
			if(pfile->f_pos > i_size){
				pfile->f_pos = i_size;
#ifdef DEBUG
				printk("\n XtvfsInodeUpdateSizeInFiles:   f_pos  [%llu], pfile = 0x%p", pfile->f_pos, pfile );
#endif
			}
			finfo = (struct xtvfs_file_info*)pfile->private_data;
			if(finfo){
				if(finfo->f_offset_end > size_sectors){
					finfo->f_offset_end = size_sectors;
#ifdef DEBUG
					printk("\n XtvfsInodeUpdateSizeInFiles:   offset+end  [%lu], pfile = 0x%p", finfo->f_offset_end, pfile );
#endif
				}
			}
        }
    }
}

/*---------------------------------------------------------------------------*/
struct file * InodeFindFile(struct inode *pinode, int b_write, unsigned long blockStart)
/*!<
  \Description: find the most appropriate file structure with current offset range
  \Parameters: 
      \- pinode : 
      \- b_write : in : if 1, the file should be open for write; if 0 - for read only
      \- blockStart : in :if equal to OFFSET_NOT_IMPORTANT, ignore, else should be in the file offset range, in blocks
  \Returns: pointer to file structure or 0 on error
\*---------------------------------------------------------------------------*/ 
{
    int i, can_write, rate = 0;
    struct xtvfs_inode_info* pinfo = InodeGetXtvfsInfo(pinode);
    struct file* pfile = 0;
	struct file* pfile_candidates[4] = {0}; /* Array of files candidates. The index in the array is the file rate*/
    struct file* ret_pfile;
	unsigned long file_offset_start, file_offset_end;
	int can_read = 0;
	int		block_size_in_sec = 0;
	
#ifdef XTVFS_PROC_FEATURE
	struct xtvfs_file_info*  finfo;
#endif /* ifdef XTVFS_PROC_FEATURE*/
	block_size_in_sec = pinode->i_sb->s_blocksize / 512;

    ret_pfile = 0;
    for(i = 0; (i < STR_MAX_LINKED) && (rate < 3); i++) {
        pfile = pinfo->i_pfile_array[i];
        if(pfile) {
            FileIsPossibleToWrite(pfile, &can_write);
			if(can_write == b_write){
			    rate = 2;
			} else if(!b_write){
			    rate = 0;
			} else{
			    continue;
			}
			rate +=  IsOffsetOK(pfile, blockStart, block_size_in_sec);
			pfile_candidates[rate] = pfile;
        }
    }
	for( rate = 3; rate >= 0; rate-- ){
		if(pfile_candidates[rate]){
			ret_pfile = pfile_candidates[rate];
			break;
		}
	}

#ifdef XTVFS_PROC_FEATURE
	/* 
	For tests only!
	Save the chosen file handle and the rate into global variables which will be read by cunit using /proc/xtvfs/xtvfs_inode_find_file 
	*/
	if (ret_pfile) {
		finfo = (struct xtvfs_file_info*)ret_pfile->private_data;
		s_inodeFindFileHandle = finfo->f_handle;
		s_inodeFindFileRate = rate;
	} else {
		s_inodeFindFileHandle = 0;
		s_inodeFindFileRate = 0;
	}
#endif /* ifdef XTVFS_PROC_FEATURE*/

	if(rate < 2 && ret_pfile) {	
		FileIsPossibleToRead(ret_pfile, &can_read);
		if (!(can_read && !b_write)){
			/* If file is opened for read and we need to read and despite all this we have rate<2 it's because  the bug we have here that 
			does not gave for RW file rate = 2 when need to read.  We don't fix this bug since it cause us other problems with choosing
			the proper file when we have RW and ReadOnly files in the same position. Anyway, we don;t want to print the warning in this case.*/
			printk("InodeFindFile  offset  [%lu], b_write=%d, ret_pfile = 0x%p, rate = %d!!!!\n", blockStart, b_write, ret_pfile, rate );
			FileGetCurrentOffsetRange(ret_pfile, &file_offset_start, &file_offset_end);
			printk("InodeFindFile  file_offset_start =  %lu, file_offset_end = %lu\n", file_offset_start, file_offset_end );
		}
	}
#ifdef DEBUG
	printk("InodeFindFile  offset  [%lu], b_write=%d, ret_pfile = 0x%p, rate = %d\n", blockStart, b_write, ret_pfile, rate );
#endif /* ifdef DEBUG*/
    return ret_pfile;
}

/*---------------------------------------------------------------------------*/
void XtvfsInodeLock(struct inode* pinode)
/*!<
  \Description: Lock inode semaphore/mutex
  \Parameters: 
      \- pinode : 
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
    mutex_lock(&pinode->i_mutex);
}

/*---------------------------------------------------------------------------*/
void XtvfsInodeUnLock(struct inode* pinode)
/*!<
  \Description: Unlock inode semaphore/mutex
  \Parameters: 
      \- pinode : 
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
    mutex_unlock(&pinode->i_mutex);
}

#define DATA_CLUSTER_BITS (15)
#define XTVFS_BYTES_PER_DATA_CLUSTER (1<<DATA_CLUSTER_BITS)
#define DATA_CLUSTER_MASK (XTVFS_BYTES_PER_DATA_CLUSTER-1)
#define XTVFS_BLOCKS_PER_DATA_CLUSTER (XTVFS_BYTES_PER_DATA_CLUSTER/512)


/*!<
  \Description: test a bit in a bit map and clear if needed
  \Parameters:  
      \- index : bit number
      \- new_cluster_stat : pointer to structure holding the bit map
      \- crear : if 1 then clear the bit
  \Returns:  value of bit
\*---------------------------------------------------------------------------*/ 
static int NewCluster_testAndClearBit(unsigned int index, struct new_cluster_stat *pnc, int clear)
{

	int isSet = 0;
	unsigned long long temp;

	assert(index < 64);

	temp = (unsigned long long)1 << index;

	if (pnc->bmp & temp)
	{
		isSet = 1;
		if (clear) {
			pnc->bmp &= ~temp; 
		}
	}
	return isSet;
}

static struct new_cluster_stat *NewCluster_Add(struct xtvfs_inode_info* pinfo)
/*!<
  \Description: Add new_cluster object to list
	when we open a file the inode may exist, in which case we do not need to bother.
	Or we open a file from disk. In such case we assume that onlu the last cluster can have newly allocated blocks.
  \Parameters:  
      \- pinfo : pointer to xtvfs_indoe_info
  \Returns: pointer to newly created list entry
\*---------------------------------------------------------------------------*/ 
{
	struct new_cluster_stat *pnc;
	/* allocate new cluster status structure */
	pnc = kmalloc(sizeof(struct new_cluster_stat), GFP_KERNEL);
	/* insert the new object */
	list_add_tail(&(pnc->list_ptr), &(pinfo->new_clusters_list)); /*insert at end */
	return pnc;
}

/*---------------------------------------------------------------------------*/
void NewCluster_BuildFromExist(struct inode* pinode)
/*!<
  \Description: build the list when handling an existing file. 
	When a file is opened the inode may exist, in which case it is updated.
	When a file is opened from disk,  the last cluster can have newly allocated blocks.
	NOTE: In absence of any other knowledge, we assume here that all blocks
	     are written before system will be un-mounteded. So, only last cluster needs to be handled
  \Parameters:  
      \- pinode : pointer to inode
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
	unsigned long 			 used;
	unsigned long long 		 temp, one_llu=1;
	struct new_cluster_stat *pnc;
    struct xtvfs_inode_info* pinfo;
	loff_t 					 i_size;

	XDEBUG_DEFINE_FUNC(NewCluster_BuildFromExist);

	pinfo = InodeGetXtvfsInfo(pinode);

	/* find if inode already have a new cluster information list */
	if (!list_empty(&(pinfo->new_clusters_list))) {
		/* already have an object */
		return;
	}
	/* if not, init an object(s) if needed */
	/* find if last cluster full use. if yes, there is no need for object */
	i_size = i_size_read(pinode);
	used = (unsigned long)i_size; /* we can do that since cluster size is in the form of 2^x */
	used = used & DATA_CLUSTER_MASK;		/* num of bytes in last cluster */
	XDEBUG_LOW_REPORT_1(0, "num of bytes in last cluster = %lu",used);
	if (!used) {
		/* no need for an object - all blocks are old */
		return;
	}
	/* find amount of sectors used in the cluster */
	used = (used + 511) >> 9;
	/* create the equvalent bit map: 
		Each bit represent a block. 
		Unused blocks (blocks above file size) will be marked by 1, indicating that they are newly allocated.
		Used block will be indicated 0.
		LSB represent lower address block
	*/
	/* Init mask to FFs (assume all are used, as it will be negate later) */
	memset(&temp, 0xFF, sizeof(temp));
	/* now set bits for all unused blocks */
	if (used <64) {
		/* adding 1 at the desired position will zero all upper bits 
			i.e FFFF + 0010 = 000F
			Note: with do not want to use 1<<64, as shifting by number of bits in a variable is not defined (K&R) 
		*/
		temp = temp + (one_llu<<used);
	}
	/* Now negate, as unused blocks are indicated by 1 i.e 000F => FFF0*/
	temp = ~temp;	
	/* Add new object to list */
	OS_CLAIM_FSCRITICAL();
	pnc = NewCluster_Add(pinfo);
	pnc->cluster = i_size>>DATA_CLUSTER_BITS;
	pnc->bmp = temp;
	OS_RELEASE_FSCRITICAL();
	return;
}

void NewCluster_AddClusters(struct inode *pinode,unsigned long block,unsigned long numsectors)
{
	int i;
	unsigned long ublock = block;
    struct xtvfs_inode_info* pinfo;
	struct new_cluster_stat *pnc;
	unsigned long long temp;

	memset(&temp, 0xFF, sizeof(temp));
	pinfo = InodeGetXtvfsInfo(pinode);
	/* need to update new clusters list */
	/* clusters were allocated, update  new cluster list */
	OS_CLAIM_FSCRITICAL();
	for (i=0;i<=(numsectors-1)/64;i++) {
		pnc = NewCluster_Add(pinfo);
		pnc->cluster = ublock/64;
		pnc->bmp = temp;
		ublock += 64;
	}
	OS_RELEASE_FSCRITICAL();
}


void NewCluster_FindRemoveAll(struct inode *pinode)
/*!<
  \Description: Remove all new_cluster object entries from list
  \Parameters:  
      \- pinfo : pointer to inode
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
	struct list_head* list_pos;
	struct list_head* list_tmp;
    struct xtvfs_inode_info* pinfo;
	struct new_cluster_stat *pnc;
	
	XDEBUG_DEFINE_FUNC(NewCluster_FindRemoveAll);
	XERR_GO(pinode);
	pinfo = InodeGetXtvfsInfo(pinode);

	/*  check if xtvfs_inode_info was just allocated  or new_clusters_list is not used yet */
	XDEBUG_ASSERT(pinfo->new_clusters_list.next!=0);
	XERR_GO(pinfo->new_clusters_list.next);

	OS_CLAIM_FSCRITICAL();
	list_for_each_safe(list_pos, list_tmp, &(pinfo->new_clusters_list)) {
		pnc = list_entry(list_pos,struct new_cluster_stat,list_ptr);
		list_del(list_pos); /* remove entry */
		kfree(pnc);
	} 
	OS_RELEASE_FSCRITICAL();
XDEBUG_EXIT_POINT
	return;
}

void NewCluster_AdjustList(struct inode *pinode)
/*!<
  \Description: Adjust new_cluster list in case of file truncation
	Search the list and remove entries that are not relevant any more.
  \Parameters:  
      \- pinode : pointer to inode
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
	struct list_head* 			list_pos;
	struct list_head* 			list_tmp;
    struct xtvfs_inode_info* 	pinfo;
	struct new_cluster_stat 	*pnc;
	unsigned long 				numClusters;
	loff_t 						i_size;
	
	XDEBUG_DEFINE_FUNC(NewCluster_AdjustList);

	pinfo = InodeGetXtvfsInfo(pinode);

	/*  check if xtvfs_inode_info was just allocated  or new_clusters_list is not used yet */
	XDEBUG_ASSERT(pinfo->new_clusters_list.next!=0);
	i_size = i_size_read(pinode);
	numClusters = (i_size>>DATA_CLUSTER_BITS);
	XDEBUG_LOW_REPORT_1(0, "new numClusters =%lu",numClusters);

	OS_CLAIM_FSCRITICAL();
	list_for_each_safe(list_pos, list_tmp, &(pinfo->new_clusters_list)) {
		pnc = list_entry(list_pos,struct new_cluster_stat,list_ptr);
		if (pnc->cluster >= numClusters) {
			list_del(list_pos); /* remove entry */
			kfree(pnc);
		}
	} 
	OS_RELEASE_FSCRITICAL();
	/* handle last cluster if needed */
	if (i_size & DATA_CLUSTER_MASK) {
		NewCluster_BuildFromExist(pinode);
	}
}


struct new_cluster_stat * NewCluster_Find(struct xtvfs_inode_info* pinfo, unsigned long cluster)
/*!<
  \Description: Remove new_cluster object to list
	when we open a file the inode may exist, in which case we do not need to bother.
	Or we open a file from disk. In such case we assume that onlu the last cluster can have newly allocated blocks.
  \Parameters:  
      \- pinfo : pointer to xtvfs_indoe_info
	  \- cluster: logical cluster offset in file
  \Returns: poimter to structre, NULL if not found 
\*---------------------------------------------------------------------------*/ 
{
	struct list_head *list_pos;
	struct new_cluster_stat *pnc, *ret;
	
	pnc = NULL;		/* init to not found */
	ret = NULL;		/* init to not found */

	list_for_each(list_pos, &(pinfo->new_clusters_list)) {
		pnc = list_entry(list_pos,struct new_cluster_stat,list_ptr);
		if (pnc->cluster == cluster) {
			ret = pnc;
			break;
		}
	} 
	return ret;
}

/*!<
  \Description: test the value of specific block. Clear if needed
  \Parameters:  
      \- pinode : pointer to inode
	\- block: block offset in file 
	\-clear: 1 - clear the status after getting it.
  \Returns: block status 
\*---------------------------------------------------------------------------*/ 
int NewCluster_TestBlock(struct inode *pinode, unsigned long block, int clear)
{
	unsigned long cluster, index;
	struct new_cluster_stat *pnc;
	int res = 0;
	struct xtvfs_inode_info* pinfo;
	
	pinfo = InodeGetXtvfsInfo(pinode);

	cluster = block/XTVFS_BLOCKS_PER_DATA_CLUSTER;
	index = block%XTVFS_BLOCKS_PER_DATA_CLUSTER;
	/* find the object for the cluster */
	OS_CLAIM_FSCRITICAL();
	pnc = NewCluster_Find(pinfo,cluster);
	if(pnc){
		/* cluster must exist if we are here */
		res = NewCluster_testAndClearBit(index, pnc,clear);
		if (!pnc->bmp) {
			/* all blocks in the cluster are old, no need for the object so remove it */
			list_del(&pnc->list_ptr); /* remove entry */
			kfree(pnc);
		}
	}
	OS_RELEASE_FSCRITICAL();
	return res;
}

void NewCluster_Print(struct inode *pinode)
/*!<
  \Description: Remove new_cluster object to list
	when we open a file the inode may exist, in which case we do not need to bother.
	Or we open a file from disk. In such case we assume that onlu the last cluster can have newly allocated blocks.
  \Parameters:  
      \- pinfo : pointer to xtvfs_indoe_info
  \Returns: non zero if not in list 
\*---------------------------------------------------------------------------*/ 
{
	struct list_head *list_pos;
	struct new_cluster_stat *pnc;
	struct xtvfs_inode_info* pinfo;
	
	XDEBUG_DEFINE_FUNC(NewCluster_Print);

	pinfo = InodeGetXtvfsInfo(pinode);

	/*  check if xtvfs_inode_info was just allocated  or new_clusters_list is not used yet */
	XDEBUG_ASSERT(pinfo->new_clusters_list.next!=0);
	
	XDEBUG_ASSERT(!list_empty(&(pinfo->new_clusters_list)));

	list_for_each(list_pos, &(pinfo->new_clusters_list)) {
		pnc = list_entry(list_pos,struct new_cluster_stat,list_ptr);
		XDEBUG_LOW_REPORT_2(0, "cluster = %lu, bmp = 0x%llx", pnc->cluster, pnc->bmp);
	} 
}

/*---------------------------------------------------------------------------*/
static void InvalidateFileCache(struct xtvfs_inode_info *pinfo)
/*!<
  \Description: invalidate cache (f_offset_end and f_offset_start) for all
  				opened handles of the file. It is necessary on truncate to prevent 
  				using obsolete cached information.
  \Parameters: 
      \- pinfo : Private XTVFS info for inode
\*---------------------------------------------------------------------------*/
{
	struct xtvfs_file_info* finfo;
	struct file *			pfile;
	int						n, did_invalidate = 0;
	
	XDEBUG_DEFINE_FUNC(InvalidateFileCache);
	
    for(n = 0; (n < STR_MAX_LINKED) ; n++) {
        pfile = pinfo->i_pfile_array[n];
        if(pfile) {
			finfo = (struct xtvfs_file_info*)pfile->private_data;
			finfo->f_offset_end   = 0;
			finfo->f_offset_start = 0;
			did_invalidate = 1;
        }
    }
	if(did_invalidate){
		XDEBUG_LOW_REPORT_1(0, "invalidated FileCache for file %s", pinfo->i_name);
	}
}

#ifdef XTVFS_PROC_FEATURE

int getInodeFindFileHandle(void)
{
	return s_inodeFindFileHandle;
}

int getInodeFindFileRate(void)
{
	
	return s_inodeFindFileRate;
}
#endif /* ifdef XTVFS_PROC_FEATURE*/

