/*****************************************************************************\
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Module interface

  ===========================================================================
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/version.h>
#include <linux/proc_fs.h>
 #include <asm/uaccess.h>


#include "xtvfs_Isuperblock.h"
#include "xtvfsapi.h"
#include "xtvfs_isuper.h"
#include "xtvfs_ifile.h"
#include "xtvfs_cma_wrap.h"
#include "xtvfs_xdebug.h"
#include "xtvfs_version.h"
#include "xtvfsdeltask.h"
#include "xtvfs_iinode.h"
#include "bda.h"
#include "XtvfsProc.h"
#include "XtvfsProcInternal.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
MODULE_LICENSE("NDS");

#define XTVFS_PROC_DIRECTORY_NAME "xtvfs"
#ifdef XDEBUG_LEVEL_FATAL_ENABLED
#define PROC_PERMITIONS 0777
#else
#define PROC_PERMITIONS 0755
#endif


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int  xtvfs_init(void); 
void  xtvfs_cleanup(void); 
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,3,0)
static struct dentry *xtvfs_mount(struct file_system_type *fs_type,
				int flags, const char *dev_name, void *data	);
#else
static int  xtvfs_get_sb(struct file_system_type *fs_type,
				int flags, const char *dev_name, void *data, struct vfsmount *mnt );
#endif
#ifdef XTVFS_PROC_FEATURE
void create_proc_entries(void) ;
void clean_proc_entries(void);
/*
	struct proc_dir_entry was changed in  kernel 3.10: read_proc_t *read_proc and write_proc_t *write_proc were deleted 
	so we should implement standard VFS read and write functions which were before and will be after
*/
static int xtvfs_proc_ver_read(struct file * pfile, char * buf,  size_t count,loff_t * offset);
static int xtvfs_proc_syncbdev_flush_period_read(struct file * pfile, 
						char * buf,  size_t count,loff_t * offset);
static int xtvfs_proc_syncbdev_flush_period_write(struct file * pfile, 
					const char * buf,  size_t count,loff_t * offset);
static int xtvfs_proc_accel_del_task_read(struct file * pfile, 
							char * buf,  size_t count,loff_t * offset);
static int xtvfs_proc_accel_del_task_write(struct file * pfile, 
							const char * buf,  size_t count,loff_t * offset);
static int xtvfs_inode_find_file_proc_read(struct file * pfile, 
							char * buf,  size_t count,loff_t * offset);
static int xtvfs_proc_disable_bh_cache_read(struct file * pfile, 
							char * buf,  size_t count,loff_t * offset);
static int xtvfs_proc_disable_bh_cache_write(struct file * pfile, 
							const char * buf,  size_t count,loff_t * offset);
static int xtvfs_proc_IO_log_read(struct file * pfile, 
							char * buf,  size_t count,loff_t * offset);
static int xtvfs_proc_IO_log_write(struct file * pfile, 
							const char * buf,  size_t count,loff_t * offset);
static int xtvfs_proc_xtvfs_flush_period_read(struct file * pfile,
									char * buf,  size_t count,loff_t * offset);
static int xtvfs_proc_xtvfs_flush_period_write(struct file * pfile, 
							const char * buf,  size_t count,loff_t * offset);
static int xtvfs_proc_average_xtvfs_flush_period_read(struct file * pfile,
									char * buf,  size_t count,loff_t * offset);
#endif /* ifdef XTVFS_PROC_FEATURE*/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
static const char VersionString[] = "@(#)XTVFS_MODULE: version 1.00a" ;

struct file_system_type xtvfs_fs_type = { 
         name:           "xtvfs", 
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,3,0)
		 mount:		     xtvfs_mount,
#else
         get_sb:         xtvfs_get_sb, 
#endif         
		 kill_sb:        kill_block_super,
         fs_flags:       FS_REQUIRES_DEV, 
         owner:          THIS_MODULE
};

#define BUILD_DATE __DATE__" " __TIME__

#ifdef XTVFS_PROC_FEATURE

static struct proc_dir_entry *xtvfs_proc_directory = NULL;

/* service (local) structure for entry in /proc */
typedef struct xtvfs_proc_dir_entry {
	char 	*Name;	/* file name */
	ssize_t (*read) (struct file *, char *, size_t, loff_t *);
	ssize_t (*write) (struct file *, const char *, size_t, loff_t *);
} XtvfsProcDirEntry;

/* /proc directory content*/
static const XtvfsProcDirEntry sXtvfsProcDirEntryArray[]={
/*	Name							Read function										Write function, 0 means no function	*/
  {"version", 						xtvfs_proc_ver_read, 							0},											/* xtvfs version */
  {"syncbdev_flush_period", 		xtvfs_proc_syncbdev_flush_period_read, 			xtvfs_proc_syncbdev_flush_period_write},	/* syncbdev flush time */
  {"accelerate_del_task", 			xtvfs_proc_accel_del_task_read, 				xtvfs_proc_accel_del_task_write},			/* Accelerate deletion task */
  {"inode_find_file", 				xtvfs_inode_find_file_proc_read, 				0},											/* heuristic function  results - for cunit tests */
  {"disable_bh_cache", 				xtvfs_proc_disable_bh_cache_read, 				xtvfs_proc_disable_bh_cache_write},			/* disable bh cache - for cunit tests */
  {"IO_log", 						xtvfs_proc_IO_log_read, 						xtvfs_proc_IO_log_write},					/* Log IO */
  {"xtvfs_flush_period",			xtvfs_proc_xtvfs_flush_period_read,				xtvfs_proc_xtvfs_flush_period_write}, 	/* xtvfs_flush_period */
  {"average_xtvfs_flush_period",	xtvfs_proc_average_xtvfs_flush_period_read,		xtvfs_proc_average_xtvfs_flush_period_write}  /* average_xtvfs_flush_period */
};

#define XTVFS_PROC_DIR_COUNT (sizeof(sXtvfsProcDirEntryArray) / sizeof(XtvfsProcDirEntry))	/* count of entries in /proc */
static struct proc_dir_entry *sProcDirEntryArray[XTVFS_PROC_DIR_COUNT] = {0};
static struct file_operations sFileOperationsArray[XTVFS_PROC_DIR_COUNT] = {{0}};


#endif
XDEBUG_DEFINE_FILE("xtvfs_imodule.c",XFS) 

/*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
/*---------------------------------------------------------------------------*/
int  xtvfs_init(void) 
/*!<
  \Description: Register XTVFS with VFS
  \Returns: : 0 on success, error code on failure
\*---------------------------------------------------------------------------*/
{
  int err;
  XTVFSSTATUS stat;
 #ifdef DEBUG
  	printk("\n xtvfs_init: off_t size = %d ", sizeof(off_t));
  	printk("\n" KERN_ALERT "xtvfs_init: DEBUG date:time = %s ", BUILD_DATE);
#endif/* DEBUG*/
	stat = XTVFS_InitOnly();
	if(stat){
  		printk("\n xtvfs_init:  XTVFS_InitNew failed stat = 0x%x", stat);
		return -EINVAL;
	}
	err = xtvfs_init_inodecache();
	if (err){
  		printk("\n xtvfs_init:  xtvfs_init_inodecache failed err = %d", err);
		return err;
	}
	err = xtvfs_init_filecache();
	if (err){
		xtvfs_destroy_inodecache();
  		printk("\n xtvfs_init:  xtvfs_init_filecache failed err = %d", err);
		return err;
	}
	err = register_filesystem(&xtvfs_fs_type);
	if (err){
		xtvfs_destroy_inodecache();
		xtvfs_destroy_filecache();
  		printk("\n xtvfs_init:  register_filesystem failed err = %d", err);
		return err;
	}
#ifdef XTVFS_PROC_FEATURE
	create_proc_entries();
#endif
	return 0;
}

#ifdef XTVFS_PROC_FEATURE
/* create file in /proc/xtvfs, encapsulates kernel versions difference */
static inline struct proc_dir_entry *XtvfsProcCreate(
		const char 						*name,		/* file name */
		umode_t 						mode, 		/* file mode */
		struct proc_dir_entry 			*parent,	/* xtvfs directory*/
        const struct file_operations 	*proc_fops	/* file operations for file */
        )
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,9,0)
	return proc_create(name, mode, parent, proc_fops);
#else
	struct proc_dir_entry *entry;
	entry = create_proc_entry(name, mode, parent);
	if (entry){
       entry->proc_fops = proc_fops;
	}
	return entry;
#endif
}

/* create files in /proc/xtvfs and saves entries in array for deletion on rmmod */
void  create_proc_entries(void) 
{
	struct file_operations *proc_fops = {0};
	int i;
	/*  Create /proc/xtvfs directory */
	xtvfs_proc_directory = proc_mkdir(XTVFS_PROC_DIRECTORY_NAME,NULL);

	for(i = 0; i < XTVFS_PROC_DIR_COUNT; i++){
		proc_fops = &sFileOperationsArray[i];
		proc_fops->read = sXtvfsProcDirEntryArray[i].read;
		proc_fops->write = sXtvfsProcDirEntryArray[i].write;
		sProcDirEntryArray[i] = XtvfsProcCreate(sXtvfsProcDirEntryArray[i].Name,
										PROC_PERMITIONS, xtvfs_proc_directory, proc_fops);
	}
}
#endif /* ifdef XTVFS_PROC_FEATURE*/


/*---------------------------------------------------------------------------*/
void  xtvfs_cleanup(void) 
/*!<
  \Description: Frees all kernel resources
\*---------------------------------------------------------------------------*/
{   
	XTVFSSTATUS stat;  
	stat = XTVFS_ShutDown();
	if(XTVFS_SUCCEED != stat){
  		printk("\n xtvfs_cleanup:  XTVFS_ShutDown failed stat = 0x%x ", stat);
	}
	xtvfs_destroy_inodecache();
	xtvfs_destroy_filecache();
#ifdef XTVFS_PROC_FEATURE
	clean_proc_entries();
#endif
	unregister_filesystem(&xtvfs_fs_type);
  
}

/*---------------------------------------------------------------------------*/
static int xtvfs_fill_super(struct super_block *sb, void *data, int silent)
/*!<
  \Description: Read XTVFS metadata and fill superblock
  \Parameters: 
      \- sb : in : superblock to be filled
      \- data :  mount options  
      \- silent :if not equal to 0, don't output debug/error messages via printk 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	struct super_block *sbn;
	sbn = xtvfs_read_super( sb, data, silent);
	if(!sbn){
  		printk("\n xtvfs_fill_super:  xtvfs_read_super failed ");
		return -EINVAL;
	}
	return 0;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,3,0)
static struct dentry *xtvfs_mount(struct file_system_type *fs_type,
								 int flags, const char *dev_name, void *data)
	/*!<
	  \Description: Read XTVFS metadata and fill superblock
	  \Implementation: delegate to Linux kernel function mount_bdev, providing it with our xtvfs_fill_super.
	  \Parameters: 
		  \- fs_type : file system info 
		  \- flags : GIGO
		  \- dev_name : devicr name
		  \- data : mount options
	  \Returns: 
	\*---------------------------------------------------------------------------*/
{
	return mount_bdev(fs_type, flags, dev_name, data, xtvfs_fill_super);
}
#else
/*---------------------------------------------------------------------------*/
static int  xtvfs_get_sb(struct file_system_type *fs_type,
        int flags, const char *dev_name, void *data, struct vfsmount *mnt)

/*!<
  \Description: Read XTVFS metadata and fill superblock
  \Implementation: delegate to Linux kernel function get_sb_bdev, providing it with our xtvfs_fill_super.
  \Parameters: 
      \- fs_type : file system info 
      \- flags : GIGO
      \- dev_name : devicr name
      \- data : mount options
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	return get_sb_bdev(fs_type, flags, dev_name, data, xtvfs_fill_super, mnt);
}
#endif


#ifdef XTVFS_PROC_FEATURE
/* remove xtvfs from /proc */
void clean_proc_entries(void)
{
	int i;

	for(i = 0; i < XTVFS_PROC_DIR_COUNT; i++){
		remove_proc_entry(sXtvfsProcDirEntryArray[i].Name, xtvfs_proc_directory);
	}
	remove_proc_entry(XTVFS_PROC_DIRECTORY_NAME, NULL);
}

/* generic function for read from /proc file. The content is generated by callback generate */
static int xtvfs_proc_read(char * buf,  size_t count, Generate generate, loff_t *offset)
{
	int 			len = 0;
	char			buffer[PROC_BUFFER_SIZE];
    unsigned long	result;
	
	if(0 == *offset){	/* only 1 line is printed (always with offset 0) */
		len = generate(buffer);
		if(len > count){
			len = count;
		}
		result = copy_to_user(buf, buffer, len);
		if(result != 0) {
			printk("\n xtvfs_proc_read: copy_to_user: result = %lu != 0, len =: %d,!!!!! ",
				   result, len);
		} else {
			*offset = len;
		}
	}
	return len;
}

/*------------------------------------------------------------------*/
/*			Generate content string for /proc files read 					*/
/*------------------------------------------------------------------*/

/*------------------------------------------------------------------*/
/*	file operations functions for /proc files read, wrappers of xtvfs_proc_read 	*/
/*------------------------------------------------------------------*/

static int xtvfs_proc_ver_read(struct file * pfile, char * buf,  size_t count, loff_t * offset)
{
	return xtvfs_proc_read(buf,  count, VersionGenerate, offset);
}


static int xtvfs_proc_IO_log_read(struct file * pfile, char * buf,  size_t count,loff_t * offset)
{
	return xtvfs_proc_read(buf,  count, IO_logGenerate, offset);
}
static int xtvfs_proc_syncbdev_flush_period_read(struct file * pfile, char * buf,  size_t count,loff_t * offset)
{
	return xtvfs_proc_read(buf,  count, DiskFlushTimeGenerate, offset);
}

static int xtvfs_inode_find_file_proc_read(struct file * pfile, char * buf,  size_t count,loff_t * offset)
{
	return xtvfs_proc_read(buf,  count, InodeFindFileGenerate, offset);
}

static int xtvfs_proc_disable_bh_cache_read(struct file * pfile, char * buf,  size_t count,loff_t * offset)
{
	return xtvfs_proc_read(buf,  count, DisableBhCacheGenerate, offset);
}

static int xtvfs_proc_accel_del_task_read(struct file * pfile, char * buf,  size_t count,loff_t * offset)
{
	return xtvfs_proc_read(buf,  count, AccelDelTaskGenerate, offset);
}
static int xtvfs_proc_xtvfs_flush_period_read(struct file * pfile, char * buf,  size_t count,loff_t * offset)
{
	return xtvfs_proc_read(buf,  count, MaxFlushPeriodGenerate, offset);
}

static int xtvfs_proc_average_xtvfs_flush_period_read(struct file * pfile,
									char * buf,  size_t count,loff_t * offset)
{
	return xtvfs_proc_read(buf,  count, FlushIntervalGenerate, offset);
}


/*------------------------------------------------------------------*/

/* Copy data from user buf to kernel buffer */
static int CopyFromUserToKernel(const char * buf,  size_t count, char buffer[PROC_BUFFER_SIZE])
{
	int len = PROC_BUFFER_SIZE - 1;

	if(len > count){
		len = count;
	}
	if(copy_from_user(buffer, buf, len)) {
		return -EFAULT;
	}
	buffer[len] = '\0';
	return len + 1;
}

/*------------------------------------------------------------------*/
/*	file operations functions for /proc files write	*/
/*------------------------------------------------------------------*/
static int xtvfs_proc_IO_log_write(struct file * pfile, const char * buf,  size_t count, loff_t * offset)
{
	int len = 0, do_io_log;
	char	buffer[PROC_BUFFER_SIZE];
	
	len = CopyFromUserToKernel(buf,  count, buffer);
	sscanf(buffer,"%d",&do_io_log);
		/* enable/disable IO log */
		DoPrintIO(do_io_log);
	return len;
}

static int xtvfs_proc_syncbdev_flush_period_write(struct file * pfile, const char * buf,  size_t count, loff_t * offset)
{
	int len = 0, rate;
	char	buffer[PROC_BUFFER_SIZE];
	
	len = CopyFromUserToKernel(buf,  count, buffer);
	sscanf(buffer,"%d",&rate);
	
	    /* now we have values from user */
	    /* set the block dev sync period */
	    SetSyncBdevRate(rate);
	return len;
}

static int xtvfs_proc_xtvfs_flush_period_write(struct file * pfile, const char * buf,  size_t count, loff_t * offset)
{
	int len = 0;
	unsigned long period;
	char	buffer[PROC_BUFFER_SIZE];
	
	len = CopyFromUserToKernel(buf,  count, buffer);
	sscanf(buffer,"%lu",&period);
	
	    /* now we have values from user */
	    /* set the max flush period */
	    SetMaxFlushPeriod(period);
	return len;
}

static int xtvfs_proc_accel_del_task_write(struct file * pfile, const char * buf,  size_t count,loff_t * offset)
{
	int len = 0, accelerate;
	static unsigned long sleep_time = 0, work_time;
	char	buffer[PROC_BUFFER_SIZE];
	
	len = CopyFromUserToKernel(buf,  count, buffer);
	sscanf(buffer,"%d",&accelerate);
	/* now we have values from user */
	/* change deletion task parmeter if needed */
	if (!sleep_time) {
		/* save current values of the software to be used for restoring.
		     It is assumed that the value is not zero, so it will done only once. */
		sleep_time = DelTaskGetSleepTimeBetweenDel();
		work_time = DelTaskGetWorkTime();
	}
	if (accelerate) {
		DelTaskSetSleepTimeBetweenDel(0);
		DelTaskSetWorkTime(1000);	/* msec */
	}
	else {
		/* restore previous values */
		DelTaskSetSleepTimeBetweenDel(sleep_time);
		DelTaskSetWorkTime(work_time);
	}
	return len;
}

static int xtvfs_proc_disable_bh_cache_write(struct file * pfile, const char * buf,  size_t count,loff_t * offset)
{
	int len = 0, disable_bh;
	char	buffer[PROC_BUFFER_SIZE];
	
	len = CopyFromUserToKernel(buf,  count, buffer);
	sscanf(buffer,"%d",&disable_bh);
	/* now we have values from user */
	/* set bh cache disable state */
	ProcSetDisableBhCache(disable_bh);
	return len;
}

#endif /* XTVFS_PROC_FEATURE */

/*---------------------------------------------------------------------------*
Modules for insmod and delmod 
*---------------------------------------------------------------------------*/
module_init(xtvfs_init);
module_exit(xtvfs_cleanup);
