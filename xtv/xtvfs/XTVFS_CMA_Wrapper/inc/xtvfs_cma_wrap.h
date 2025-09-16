/**********************************************\
INCLUDE FILES
\**********************************************/
#include "xsector.h"

/*****************************************************************************\ 
  \Definitions 
\*****************************************************************************/ 

#define XTVFS_MAX_HIERARCHY_LEVEL 10

#ifndef NO_KERNEL_LOC
	#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,39) || (!defined(CONFIG_LOCK_KERNEL))
		#define NO_KERNEL_LOC
	#endif
#endif

#ifdef NO_KERNEL_LOC
#define LOCK_KERNEL_IF_NEED
#define UNLOCK_KERNEL_IF_NEED
#else
#define LOCK_KERNEL_IF_NEED lock_kernel();
#define UNLOCK_KERNEL_IF_NEED unlock_kernel();
#endif

struct xtvfs_file_info {
  unsigned long    f_offset_start;
  unsigned long    f_offset_end;
  XSECTOR          f_lba_start;
  int              f_handle; 
  unsigned long    f_request_offset_start;
  unsigned long    f_request_offset_end;
};


struct drobj;
struct pc_file_t;

/*---------------------------------------------------------------------------*/
int NameFromInode(struct inode *pdir, char* name, int bdir, int maxsize);
/*!<
  \Description: build full name by directory pdir and file name pdentry
  \Parameters: 
      \- pdir : directory 
      \- bdir : if !=0 make dir name (add \) 
      \- name : result
	  \- maxSize: in : name buffer allocated size
      \Returns: name lenght (\0 including) on succeess, 0 on error */
/*---------------------------------------------------------------------------*/
int BuildName(struct inode *pdir, struct dentry *pdentry, char* name, int maxSize);
/*!<
  \Description: build full name by directory pdir and file name pdentry
  \Parameters: 
      \- pdir : directory 
      \- pdentry : file 
      \- name : result
	returns: name lenght on success, 0 on error
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
int NameFromDentry(struct dentry* pparent, char* name, int maxsize);
/*!<
  \Description: build full name by directory pdir and file name pdentry
  \Parameters: 
      \- pparent : directory 
      \- name : result
	  \- maxsize: in : size of buffer, allocated for name
  \Returns: name lenght (\0 including) on succeess, 0 on error 
\*---------------------------------------------------------------------------*/

/* 
Description:
	Get the value of the block device sync 
	Return:
	block dev sync period. Scale: period (sec) = value / 10
*/
int GetSyncBdevRate(void);

/* 
Description:
	Set the value of the block device sync 
	In:
	block dev sync period. Scale: period (sec) = value / 10
*/
void SetSyncBdevRate(int val);

int FileIsStream(struct dentry *pdentry);
int FileNameIsStream(const char *pname, int len);
int XTVFS_InodeRead(int sbno, XSECTOR sector, unsigned int num, char* fullPath, time_t* punixTime, unsigned int* ptype, loff_t* psize, unsigned long* pblocks, char* name );
int XTVFS_InodeWrite(struct inode *pinode);
int XTVFS_ReadDir(int sbno, XSECTOR sector, unsigned int num, struct  drobj** ppmom, struct drobj** ppobj, char* name,
		  unsigned int* pd_type, unsigned long *pino_num);
unsigned int GetModificationTime(int handle, unsigned short *time, unsigned short *date);
int TranslateDosDate2Unix(unsigned short time,unsigned short date);
XTVFSSTATUS XtvfsUpdateSize(int handle, loff_t size, int b_nonconditional, XSECTOR lba);
int  XtvfsInodeCount(int handle);
void XtvfsUpdatePreallocateFlag(struct file* filp, loff_t size);
int XtvfsUpdateSizeData(struct file *filp, loff_t pos);
loff_t XtvfsGetBytes2Subtruct(int handle);
XTVFSSTATUS XTVFS_DataAllocate(struct pc_file_t *pfile, XI64* offset, XULONG* pLastAllocationStart,
								XSECTOR* lba_for_write, XULONG* numAlocatedSectors, struct inode *pinode);
int GetBlocksData( xtvfsFile handle,unsigned long ublock,LBA *lba, int create, unsigned long* pLastallocationStart, struct inode *pinode);
struct drobj* DrobjGetByAddress(int ppartno,XSECTOR block, unsigned int index);
void XTVFS_GetDataFromPobj(struct drobj* pobj, char* name, unsigned long *pino_num, unsigned int* pd_type);

int xtvfs_get_file_block(
    struct file *		filp,         /*in file*/
    long				iblock,       /*in block number (file offset)*/
    struct buffer_head *bh_result,    /*out bh to be filled*/
    int					b_write        /*in*/
);

struct xtvfs_file_info* FInfoRequestSet(struct file *file, loff_t offset, loff_t requestedFileSize);
long xtvfs_fallocate(struct file *file, int mode, loff_t offset, loff_t len);




