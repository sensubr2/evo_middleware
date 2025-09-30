
#include<stdio.h>
#include<string.h>
#include <sys/dir.h>
#include <fcntl.h>
#include <sys/mount.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <sys/stat.h>
#if defined (_STORAGE_LINUX_STB)
#include <rpc/rpc.h>
#include <rpc/pmap_prot.h>
#include <rpc/pmap_clnt.h>
#include <sys/socket.h>
#define  _LINUX_IN_H
#include <linux/nfs_mount.h>
#undef  _LINUX_IN_H
#include <sys/types.h>
#include <sys/utsname.h>
#include <arpa/inet.h>
#endif
#include <dirent.h>


/* private include */
#include <storage_priv.h>

#if defined(ENABLE_PROCESS_PRIVILEGE) && defined (ENABLE_INFINITE_UX_SUPPORT)
#define ACCESS_PERM_777  (S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP |  S_IXGRP | S_IROTH | S_IWOTH | S_IXOTH)
#define ACCESS_PERM_666  (S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH)

#define NDS_MW  10000
#define NDS_U1  10001

#define DB_PATH  "/mnt/db"
#endif

#if defined (_STORAGE_LINUX_STB)
/*@{*/
#define MOUNT_VERSION         2
#define MOUNT_TIME               7
#define MOUNT_RETRANS         3
#define MOUNT_ACREGMIN       3
#define MOUNT_ACREGMAX     60
#define MOUNT_ACDIRMIN      30
#define MOUNT_ACDIRMAX      60
#define MOUNT_NAMLEN        256
/*@}*/

/** @name Macros defining NFS Mount demon
 *
 */
/*@{*/
#define MNTVERSION               1U
#define MNTDEMON               100005U
#define MNTPROCESS           1U
#define DIR_SIZE              1024U

/**
 * @brief length of NFS Root Directory name 
 */
#define ROOTHANDLESIZE     32U
#ifndef NFS_FHSIZE
/**
 * @brief NFS Root FileHandle name size  
 */
#define NFS_FHSIZE   32U
#endif

/**
 * @brief NFS Root FileHandle.
 */
typedef char roothandle[ROOTHANDLESIZE];

/**
 * @brief output of callrpc is stored into this structure
 */
struct mountoutput_t {
   uint32_t mount_error;
   roothandle rootfilehandle;

};
/**
 * @brief output of callrpc is stored into this structure
 */
typedef struct mountoutput_t mountoutput;
/** @name NFS Mount Flags
 *
 */

#endif

/** @name MHSBFS file system block information
 *
 */
/*@{*/
#define N_BLOCKS_PER_CLUSTER_BIT    "12"
#define N_BLOCKS                    "0"
/*@}*/
#define MAX_SYSFS_ENTRY_SIZE 	100
#define MAX_BUFFER_SIZE	 10
#define SUCCESS 0
#define FAILURE -1
#define UBI_VOL_IOC_MAGIC 'O'
/* Start UBI volume update */
#define UBI_IOCVOLUP _IOW(UBI_VOL_IOC_MAGIC, 0, int64_t)

#define STORAGE_FORMAT_UTIL_FLASH "flash_eraseall"
#define STORAGE_FORMAT_UTIL_EXT2 "mke2fs"
#define STORAGE_FORMAT_UTIL_EXT_UPGRADE "tune2fs"
#define STORAGE_FORMAT_UTIL_EXT3 "mkfs.ext3"
#define STORAGE_FORMAT_UTIL_EXT4 "mkfs.ext4"
#define STORAGE_FORMAT_UTIL_XTV "xtvfs_format"
#define STORAGE_FORMAT_UTIL_MHSBFS "MkMhwSbfs"
#define STORAGE_FSCHECK_UTIL_EXT "e2fsck"
#define STORAGE_FSCHECK_UTIL_MHSBFS "MhwSbfsCk"

int32_t _storage_dbug_level = 0;
extern size_t nvramfs_sbsize;
extern off_t nvramfs_sboffset;
extern unsigned char * nvramfs_sb;
#ifdef _STORAGE_NVRAMFS_V2 
extern unsigned int nvramfs_pagesize;
extern unsigned int nvramfs_pagestart;
#endif




