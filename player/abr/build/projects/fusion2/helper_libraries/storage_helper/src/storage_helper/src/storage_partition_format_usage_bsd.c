/**
 * @file storage_partition_format_usage_bsd.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2007
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project    $project $
 * @component     $component $
 * @interface     $filename$
 * @identifier    $id   $
 * @creation      $date $
 * @author     $author $
 * @version    $revision $
 * @modification  $author:$$date:$$modtime:$
 *
 * @brief   Convert request/response objects into byte array buffer
 *    Convert byte array buffer into request/response objects
 */

/*****************************************************************************/
/*** I N C L U D E S *********************************************************/
/*****************************************************************************/

/* posix headers */
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stropts.h>
#include <errno.h>

/* platform headers */
#if defined (_STORAGE_BSD)
#include <flash.h>
#endif

/* private headers */
#include <storage_priv.h>

int32_t _storage_dbug_level = 0;

extern size_t nvramfs_sbsize;
extern off_t nvramfs_sboffset;
extern unsigned char * nvramfs_sb;

/*****************************************************************************/
/*** S T A T I C *************************************************************/
/*****************************************************************************/

/*****************************************************************************/
/*** P U B L I C  I N T E R F A C E ******************************************/
/*****************************************************************************/
int mount(const char * specialfile, 
          const char * dir, 
          const char * filesystemtype, 
          unsigned long rwflag, 
          const void * data);
int umount(const char * specialfile);

/**
 ******************************************************************
 *
 *  @brief Mounts the specified partition at the specified mount point.
 *  Internally calls the mount system call.
 *
 * @param[in] mountPoint - mount point
 * @param[in] partitionInfo - partition name and file system type
 * @param[in] mountFlags - (read-only/read-write)
 * @param[in] mountData - specific to file system
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_mount_partition(
      const XStoreMountPoint mountPoint,
      const XStorePartitionInfo * const partitionInfo,
      const uint32_t mountFlags,
      const void * const mountData)
{
   char * fstype;
   void * data;
   int32_t ret;
   nfs_args_st_t * nfs_args_st = NULL;
   XStoreFSNFSMount * pXStoreFSNFSMount = NULL;

   DBUG_ENTER("xstore_mount_partition");
   DBUG_PRINT("xstore_mount_partition", ("  mountPoint  = %s", mountPoint));
   if (partitionInfo->type != XSTORE_FS_NFS)
   {
      DBUG_PRINT("xstore_mount_partition", ("  device name = %s", partitionInfo->device.name));
   }
   DBUG_PRINT("xstore_mount_partition", ("  type        = %d", partitionInfo->type));

   data = (void *)mountData;

   switch(partitionInfo->type)
   {
      case XSTORE_FS_NFS:
         {
            fstype = "MHNFS";
            pXStoreFSNFSMount = (XStoreFSNFSMount *)mountData;
            nfs_args_st = (nfs_args_st_t *)STORAGE_MALLOC(sizeof(nfs_args_st_t));
            if (nfs_args_st == NULL)
            {
               DBUG_PRINT("xstore_mount_partition", ("malloc() failed, errno = %d", errno));
               goto _storage_mount_error;
            }
            DBUG_PRINT_MEM("xstore_mount_partition", nfs_args_st);
            memset(nfs_args_st, 0, sizeof(nfs_args_st_t));

            nfs_args_st->version_id = K_VERSION_ID;
            nfs_args_st->nfs_srv_ip_addr = (int)(pXStoreFSNFSMount->serverIpAddress);
            nfs_args_st->nfs_srv_mnt_pt = pXStoreFSNFSMount->serverMountPoint;
            nfs_args_st->nfs_clt_machine_name = "STB_NAME";
            if (pXStoreFSNFSMount->serverPort == 0)
            {
               nfs_args_st->use_portmapper = 1;
            }
            else
            {
               nfs_args_st->nfs_srv_port = pXStoreFSNFSMount->serverPort;
            }
            data = (void *)nfs_args_st;
            break;
         }
      case XSTORE_FS_EXT2:
         {
            fstype = "ext2";
            break;
         }
      case XSTORE_FS_EXT3:
         {
            fstype = "ext3";
            break;
         }
      case XSTORE_FS_XTV:
         {
            fstype = "xtvfs";
            break;
         }
      case XSTORE_FS_MHSBFS:
         {
            fstype = "MHSBFS";
            break;
         }
      case XSTORE_FS_MHFFS:
         {
            fstype = "MHFFS";
            break;
         }
      case XSTORE_FS_MHNVRAMFS:
         {
            fstype = "MHNVRAMFS";
            data = &nvramfs_sboffset;
            break;
         }
      case XSTORE_FS_MHPLUGFS:
         {
            fstype = "MHPLUGFS";
            break;
         }
      default:
         {
            DBUG_PRINT("xstore_mount_partition", ("invalid paramater"));
            errno = EINVAL;
            goto _storage_mount_error;
         }
   }

   if (partitionInfo->type == XSTORE_FS_NFS)
   {
      ret = mount(NULL, mountPoint, fstype, mountFlags, data);
   }
   else
   {
      ret = mount(partitionInfo->device.name, mountPoint, fstype, mountFlags, data);
   }
   if (ret != 0)
   {
      DBUG_PRINT("xstore_mount_partition", ("mount() failed, ret = %d, errno = %d", ret, errno));
      goto _storage_mount_error;
   }

   if (nfs_args_st != NULL) {STORAGE_FREE(nfs_args_st);}
   DBUG_RETURN(0);

_storage_mount_error:
   if (nfs_args_st != NULL) {STORAGE_FREE(nfs_args_st);}
   DBUG_RETURN(-1);
}

/**
 ******************************************************************
 *
 * @brief Unmount the specified partition from the file system
 *
 * @param mountPoint - mount point for unmounting
 * @param unmountFlags - flags for unmounting
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_unmount_partition(
      const XStoreMountPoint mountPoint,
      const uint32_t unmountFlags)
{
   int32_t ret;

   DBUG_ENTER("xstore_unmount_partition");
   DBUG_PRINT("xstore_unmount_partition", ("  mountPoint   = %s", mountPoint));
   DBUG_PRINT("xstore_unmount_partition", ("  unmountFlags = %d", unmountFlags));

   ret = umount(mountPoint);
   if (ret != 0)
   {
      DBUG_PRINT("xstore_unmount_partition", ("umount failed, ret = %d, errno = %d", ret, errno));
      DBUG_RETURN(-1);
   }

   DBUG_RETURN(0);
}

/**
 ******************************************************************
 *
 * @brief Format a partition ready to use
 *
 * @param[in] partition - device name, file system type
 * @param[in] fsData - file system specific data
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */

int32_t xstore_format_partition(
      const XStorePartitionInfo   * const partition,
      const void * const fsData)
{
   int32_t fd, ret;
   struct CDI_flash_ioctl_param_t iocmd_erase;

   DBUG_ENTER("xstore_format_partition");
   DBUG_PRINT("xstore_format_partition", ("  device name = %s", partition->device.name));
   DBUG_PRINT("xstore_format_partition", ("  type        = %d", partition->type));

   switch(partition->type)
   {
      case XSTORE_FS_EXT2:
      case XSTORE_FS_EXT3:
      case XSTORE_FS_XTV:
      case XSTORE_FS_MHSBFS:
      case XSTORE_FS_MHPLUGFS:
         break;
      case XSTORE_FS_MHFFS:
         {
            DBUG_PRINT("xstore_format_partition", ("Erasing the flash memory"));
            memset(&iocmd_erase, 0, sizeof(struct CDI_flash_ioctl_param_t));

            fd = open(partition->device.name, O_RDWR);
            if (fd < 0)
            {
               DBUG_PRINT("xstore_format_partition", ("open() %s failed", partition->device.name));
               DBUG_RETURN(-1);
            }

            iocmd_erase.cmd = FLASH_ERASE_ALL;
            ret = ioctl(fd, IOCFLASH, &iocmd_erase);
            if (ret != 0)
            {
               DBUG_PRINT("xstore_format_partition", ("ioctl() failed for erasing"));
               close(fd);
               DBUG_RETURN(-1);
            }

            ret = close(fd);
            if (ret != 0)
            {
               DBUG_PRINT("xstore_format_partition", ("close() fd = %d failed", fd));
               DBUG_RETURN(-1);
            }
         }
         break;
      case XSTORE_FS_MHNVRAMFS:
         {
            if ((nvramfs_sb != NULL) &&
                  (nvramfs_sbsize > 0) && (nvramfs_sbsize < 1024) &&
                  (nvramfs_sboffset >= 0) && (nvramfs_sboffset < 8192))
            {
               fd = open(partition->device.name, O_RDWR);
               if (fd < 0)
               {
                  DBUG_PRINT("xstore_format_partition", ("open %s failed, errno = %d", partition->device.name, errno));
                  DBUG_RETURN(-1);
               }
               else
               {
                  ret = lseek(fd, nvramfs_sboffset, SEEK_SET);
                  if (ret != nvramfs_sboffset)
                  {
                     DBUG_PRINT("xstore_format_partition", ("lseek failed, errno = %d", errno));
                     close(fd);
                     DBUG_RETURN(-1);
                  }
                  else
                  {
                     ret = write(fd, nvramfs_sb, nvramfs_sbsize);
                     if (ret != nvramfs_sbsize)
                     {
                        DBUG_PRINT("xstore_format_partition", ("write failed, errno = %d", errno));
                        close(fd);
                        DBUG_RETURN(-1);
                     }
                     close(fd);
                  }
               }
            }
         }
         break;
      default:
         DBUG_RETURN(-1);
   }
   DBUG_RETURN(0);
}

/**
 ******************************************************************
 *
 * @brief Check the filesystem held on a partition for inconsistencies
 *
 * @param[in] partition - file system type and deive name
 * @param[in] checkFlags - file system consistency check flags
 *
 *
 * @return 0/-1 on success/fail
 *
 *
 *******************************************************************
 */
int32_t xstore_check_partition(
      const XStorePartitionInfo    * const partition,
      const uint32_t               checkFlags)
{
   DBUG_ENTER("xstore_check_partition");
   DBUG_PRINT("xstore_check_partition", ("  device name = %s", partition->device.name));
   DBUG_PRINT("xstore_check_partition", ("  type        = %d", partition->type));
   DBUG_PRINT("xstore_check_partition", ("  checkFlags  = %d", checkFlags));

   switch(partition->type)
   {
      case XSTORE_FS_EXT2:
      case XSTORE_FS_EXT3:
      case XSTORE_FS_XTV:
      case XSTORE_FS_MHSBFS:
      case XSTORE_FS_MHFFS:
      case XSTORE_FS_MHNVRAMFS:
      case XSTORE_FS_MHPLUGFS:
         break;
      default:
         DBUG_RETURN(-1);
   }
   DBUG_RETURN(0);
}

