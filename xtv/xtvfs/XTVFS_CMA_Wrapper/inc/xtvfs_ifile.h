#include <linux/version.h>
#define xoff_t loff_t
extern struct file_operations xtvfs_file_operations;
extern struct file_operations xtvfs_stream_file_operations;

/*
Translates the block numbers relative to the beginning of the file into logical
block numbers relative to positions of the block in the disk partition.
Parameters: 
      pinode : file inode;
	iblock: block number from the beginning of the file;
	bh_result: pointer to buffer_head structure, b_rsector field of which shold be filled; 
	create: if nonzero and iblock block of file doesn't exist, create it.
*/
int xtvfs_get_block(struct inode *inode, long iblock,
			 						struct buffer_head *bh_result, int create);

/*
Executes auxiliary function, defined by parameter cmd. 
Parameters: 
      pinode : file inode
      pfile : 	file info structrure
      cmd : 	function, to be executed, the same as parameter of ioctl system call 
       arg :	function argument.
Possible values of cmd:
I_XTVFS_CUT	- cut from head of file. In parameter arg - number of sectors to cut
I_XTVFS_DIVIDE	- file devide.	In parameter arg - pointer to  XTVFS_DIVIDE_PARAM: 
I_XTVFS_MIN_OFFSET_GET	returnes in arg pointer (loff_t*) to minimal file read position. 
*/
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36)
	int xtvfs_ioctl(struct inode *pinode, struct file *pfile,
							unsigned int cmd, unsigned long arg);
#else
	long xtvfs_ioctl(struct file *pfile,
							unsigned int cmd, unsigned long arg);
#endif


/*
Reads count bytes from a file starting at position *offset; 
the value *offset (which usually corresponds to the file pointer) 
is then incremented. 
*/
ssize_t xtvfs_read (struct file * file, char * buf,  size_t count,loff_t * offset);
ssize_t xtvfs_stream_read (struct file * pfile, char * buf,  size_t count,loff_t * offset);

/*
Writes count bytes into a file starting at position *offset; 
the value *offset (which usually corresponds to the file pointer) 
is then incremented. 
*/
ssize_t xtvfs_write(struct file * file, const char * buf,  size_t count,loff_t * offset); 
ssize_t xtvfs_stream_write(struct file * pfile, const char * buf,  size_t count,loff_t * offset); 

/*
Opens a file by creating a new file object and linking it 
to the corresponding inode object.
*/
int xtvfs_open (struct inode * inode,  struct file* file );

/*
Called when a reference to an open file is closed-that is, 
when the f_count field of the file object is decremented.
*/
int xtvfs_flush (struct file * file
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,18)
				 ,  fl_owner_t id
#endif
);
/*
Releases the file object. Called when the last reference to an open file 
is closed-that is, when the f_count field of the file object becomes 0. 
*/
int xtvfs_release (struct inode * inode, struct file * file);

/*
Writes all cached data of the file to disk.
If datasync = 1, only file data should be flushed.  
*/
int xtvfs_fsync (struct file * file, 
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,35)
				 struct dentry* dentry, 
#endif
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,1,0)
				 loff_t start, loff_t end,
#endif
				 int datasync);

int xtvfs_stream_seek_ex (struct file *file, loff_t offset, int origin, loff_t* pres_offset  );
loff_t xtvfs_stream_seek (struct file *pfile, loff_t offset, int origin );
int xtvfs_data_seek_ex (struct file *pfile, loff_t offset, int whence, loff_t*  pres_offset);
loff_t xtvfs_data_seek (struct file *pfile, loff_t offset, int whence );
int FileGetCurrentOffsetRange(struct file *pfile, unsigned long *poffsetStart, unsigned long *poffsetEnd);
int FileIsPossibleToWrite(struct file *pfile, int *b_canWrite);
int FileIsPossibleToRead(struct file *pfile, int *b_canRead);
int FileGetHandle(struct file *pfile);
int xtvfs_init_filecache(void); 
void xtvfs_destroy_filecache(void); 


