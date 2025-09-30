/**
 * @file storage_partition_format_usage_win.c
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
/* private include */
#include <storage_priv.h>
#include <private/private_xstd.h>
#include <private/private_mount.h>

#include <fcntl.h>
#include <spawn.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>


int32_t _storage_dbug_level = 0;

extern size_t nvramfs_sbsize;
extern off_t nvramfs_sboffset;
extern unsigned char * nvramfs_sb;

#define N_BLOCKS_PER_CLUSTER_BIT    "12"
#define N_BLOCKS                    "0"
#define CMD_ARGS_NB                 6

/*****************************************************************************/
/*** S T A T I C *************************************************************/
/*****************************************************************************/

/*****************************************************************************/
/*** P U B L I C  I N T E R F A C E ******************************************/
/*****************************************************************************/
/**
 ******************************************************************
 *
 * @brief Mounts the specified partition at the specified mount point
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
   char * fstype = NULL;
   void * data;
   int32_t ret;
   nfs_args_st_t * nfs_args_st = NULL;
   XStoreFSNFSMount * pXStoreFSNFSMount = NULL;
   uint8_t       ui8Status = 0U;
    XStoreFSEXTMount *pXStoreFSEXTMount;
    
   DBUG_ENTER("xstore_mount_partition");

   do
   {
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
                  ui8Status = 1U;
                  break;
               }
               DBUG_PRINT_MEM("xstore_mount_partition", nfs_args_st);
               memset(nfs_args_st, 0, sizeof(nfs_args_st_t));

               nfs_args_st->version_id = K_VERSION_ID;
               nfs_args_st->nfs_srv_ip_addr = (int)(pXStoreFSNFSMount->serverIpAddress);
               nfs_args_st->nfs_srv_mnt_pt = pXStoreFSNFSMount->serverMountPoint;
               nfs_args_st->nfs_clt_machine_name = "STB_NAME";
               if (pXStoreFSNFSMount->serverPort == 0U)
               {
                  nfs_args_st->use_portmapper = 1U;
               }
               else
               {
                  nfs_args_st->nfs_srv_port = pXStoreFSNFSMount->serverPort;
               }
               data = (void *)nfs_args_st;
               break;
            }
            /*
            For EXT2/3 filesystem mount use case is like this.
            1)If mountdata is NULL or flags (in mountdata) is  XSTORE_MOUNT_EXT_NONE(i.e no jounalling), mount EXT2 filesystem
            2)If flags (in mountdata) is  WRITEBACK and partition contains EXT3 filesystem, mount EXT3 filesystem in WRITEBACK journalling mode.
            3)If flags (in mountdata) is  ORDERED and partition contains EXT3 filesystem, mount EXT3 filesystem in ORDERED journalling mode.
            4)If flags (in mountdata) is  JOURNALED and partition contains EXT3 filesystem, mount EXT3 filesystem in JOURNALED mode.
            */
            case XSTORE_FS_EXT_GENERIC:
                {
                    if(mountData == NULL)
                    {
                        fstype = "ext2";
                        DBUG_PRINT("xstore_mount_partition", ("mounting EXT2 fs as mountData is NULL."));                       
                    }
                    else
                    {
                        pXStoreFSEXTMount = (XStoreFSEXTMount *)mountData;
                        DBUG_PRINT("xstore_mount_partition", ("EXT Mount flags = %lu",pXStoreFSEXTMount->flags));
                        if(pXStoreFSEXTMount->flags  == XSTORE_MOUNT_EXT_NONE)
                        {
                            fstype = "ext2";
                            DBUG_PRINT("xstore_mount_partition", ("mounting EXT2 fs as flag is 0."));
                        }
                        else if((partitionInfo->features &  XSTORE_PARTITION_FEATURE_EXT3) == XSTORE_PARTITION_FEATURE_EXT3)
                        {
                            if(pXStoreFSEXTMount->flags  == XSTORE_MOUNT_EXT_WRITEBACK)
                            {
                                fstype = "ext3";
                                data = (void *)"data=writeback";
                                DBUG_PRINT("xstore_mount_partition", ("mounting in writeback journalling mode."));
                            }
                            else if(pXStoreFSEXTMount->flags  == XSTORE_MOUNT_EXT_ORDERED)
                            {
                                fstype = "ext3";
                                data = (void *) "data=ordered";
                                DBUG_PRINT("xstore_mount_partition", ("mounting in ordered journalling mode."));
                            }
                            else if(pXStoreFSEXTMount->flags  == XSTORE_MOUNT_EXT_JOURNALED)
                            {
                                fstype = "ext3";
                                data = (void *)"data=journal";
                                DBUG_PRINT("xstore_mount_partition", ("mounting in  journalling mode."));
                            }
                            else
                            {
                                DBUG_PRINT("xstore_mount_partition", ("invalid paramater XStoreFSEXTMount->flags = %lu",pXStoreFSEXTMount->flags));
                                errno = EINVAL;
                                ui8Status = 1U;
                            }
                        }
                        else
                        {
                            DBUG_PRINT("xstore_mount_partition", ("invalid paramater. flags = %lu features = %lu",pXStoreFSEXTMount->flags,partitionInfo->features));
                            errno = EINVAL;
                            ui8Status = 1U;
                        }
                    }
                }
                break;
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
               ui8Status = 1U;
               break;
            }
      }

      if ( ui8Status )
      {
         break;
      }

      if (partitionInfo->type == XSTORE_FS_NFS)
      {
         ret = stbs_mount(NULL, mountPoint, fstype, mountFlags, data);
      }
      else
      {
         ret = stbs_mount(partitionInfo->device.name, mountPoint, fstype, mountFlags, data);
      }
      if (ret != 0)
      {
         DBUG_PRINT("xstore_mount_partition", ("mount() failed, ret = %ld, errno = %d", ret, errno));
         ui8Status = 1U;
         break;
      }

      if (nfs_args_st != NULL) {STORAGE_FREE(nfs_args_st);}
   }while (0);

   if ( ui8Status)
   {
      if (nfs_args_st != NULL) {STORAGE_FREE(nfs_args_st);}
      DBUG_RETURN(-1);
   }
   else
   {
      DBUG_RETURN(0);
   }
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
   DBUG_PRINT("xstore_unmount_partition", ("  unmountFlags = %ld", unmountFlags));

   ret = stbs_umount(mountPoint);
   if (ret != 0)
   {
      DBUG_PRINT("xstore_unmount_partition", ("umount failed, ret = %ld, errno = %d", ret, errno));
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
      const XStorePartitionInfo  * const partition,
      const void * const fsData)
{
   int fd;
   int32_t status, ret, iter;
   off_t RetOffset;
   ssize_t RetSize;
   pid_t pid;
   pid_t Retpid;
   char * path, * execName;
   char * fileExt = ".dll";
   char * spawn_args[CMD_ARGS_NB];

   DBUG_ENTER("xstore_format_partition");
   DBUG_PRINT("xstore_format_partition", ("  device name = %s", partition->device.name));
   DBUG_PRINT("xstore_format_partition", ("  type        = %d", partition->type));

   for (iter = 0 ; iter < CMD_ARGS_NB ; iter++)
   {
      spawn_args[iter] = (char *)0;
   }

   switch(partition->type)
   {
      case XSTORE_FS_EXT_GENERIC:
      case XSTORE_FS_MHFFS:
      case XSTORE_FS_MHPLUGFS:
         DBUG_RETURN(0);
      case XSTORE_FS_MHNVRAMFS:
         {
            /* Execute the nvram mkfs and quit */
            if ((nvramfs_sb != NULL) &&
                  (nvramfs_sbsize > 0U) && (nvramfs_sbsize < 1024U) &&
                  (nvramfs_sboffset >= 0) && (nvramfs_sboffset < 32708))
            {
               fd = open(partition->device.name, O_RDWR);
               if (fd < 0)
               {
                  DBUG_PRINT("xstore_format_partition", ("open %s failed, errno = %d", partition->device.name, errno));
                  DBUG_RETURN(-1);
               }
               else
               {
                  RetOffset= lseek(fd, nvramfs_sboffset, SEEK_SET);
                  if (RetOffset != nvramfs_sboffset)
                  {
                     DBUG_PRINT("xstore_format_partition", ("lseek failed, errno = %d", errno));
                     close(fd);
                     DBUG_RETURN(-1);
                  }
                  else
                  {
                     RetSize = write(fd, nvramfs_sb, nvramfs_sbsize);
                     if ( ( RetSize < 0 ) || ( (size_t)RetSize != nvramfs_sbsize) )
                     {
                        DBUG_PRINT("xstore_format_partition", ("write failed, errno = %d", errno));
                        close(fd);
                        DBUG_RETURN(-1);
                     }
                     close(fd);
                  }
               }
            }
            DBUG_RETURN(0);
         }
      case XSTORE_FS_XTV:
         {
            execName = "xtvfs_format";
            spawn_args[0] = "xtvfs_format.dll";
            spawn_args[1] = partition->device.name;
         }
         break;
      case XSTORE_FS_MHSBFS:
         {
            execName = "MkMhwSbfs";
            spawn_args[0] = "MkMhwSbfs.dll";
            spawn_args[1] = partition->device.name;
            spawn_args[2] = N_BLOCKS_PER_CLUSTER_BIT;
            spawn_args[3] = N_BLOCKS;
         }
         break;
      default:
         DBUG_RETURN(-1);
   }

   path = (char *)storage_tool_research(execName, fileExt, ( strlen(execName) + strlen(fileExt) ));
   if (path == NULL)
   {
      DBUG_PRINT("xstore_format_partition", ("%s%s not found", execName, fileExt));
      DBUG_RETURN(-1);
   }

   ret = posix_spawn(&pid, path, NULL, NULL, spawn_args, NULL);
   if (ret != 0)
   {
      DBUG_PRINT("xstore_format_partition", ("Cannot spawn the new process, error = %ld", ret));
      STORAGE_FREE(path);
      DBUG_RETURN(-1);
   }
   else
   {
      /* This is the spawned process */
      Retpid = waitpid(pid, (int *)&status, 0);
      Retpid = Retpid; /* To avoid MISARA warning*/
      if (WIFEXITED(status))
      {
         DBUG_PRINT("xstore_format_partition", ("child exited, status = %ld", WEXITSTATUS(status)));
         if (WEXITSTATUS(status) != 0)
         {
            DBUG_PRINT("xstore_format_partition", \
                  ("Process %s for %s returns %ld", spawn_args[0], spawn_args[1], WEXITSTATUS(status)));
         }
      }
      else
      {
         DBUG_PRINT("xstore_format_partition", ("Unexpected status (0x%lx)", status));
      }
   }
   STORAGE_FREE(path);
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
 *******************************************************************
 */
int32_t xstore_check_partition(
      const XStorePartitionInfo    * const  partition,
      const uint32_t               checkFlags)
{
   int32_t status, ret, iter;
   pid_t pid;
   pid_t Retpid;
   char * path, * execName;
   char * fileExt = ".dll";
   char * spawn_args[CMD_ARGS_NB];

   DBUG_ENTER("xstore_check_partition");
   DBUG_PRINT("xstore_check_partition", ("  device name = %s", partition->device.name));
   DBUG_PRINT("xstore_check_partition", ("  type        = %d", partition->type));
   DBUG_PRINT("xstore_check_partition", ("  checkFlags  = %ld", checkFlags));

   for (iter = 0 ; iter < CMD_ARGS_NB ; iter++)
   {
      spawn_args[iter] = (char *)0;
   }

   switch(partition->type)
   {
      case XSTORE_FS_EXT_GENERIC:
      case XSTORE_FS_XTV:
      case XSTORE_FS_MHFFS:
      case XSTORE_FS_MHNVRAMFS:
      case XSTORE_FS_MHPLUGFS:
         {
            DBUG_RETURN(0);
         }
      case XSTORE_FS_MHSBFS:
         {
            execName = "MhwSbfsCk";
            spawn_args[0] = "MhwSbfsCk.dll";
            spawn_args[1] = partition->device.name;
            if ((checkFlags & XSTORE_CHECK_FORCE_CHECK) == XSTORE_CHECK_FORCE_CHECK)
            {
               spawn_args[2] = "-f";
            }

            break;
         }
      default:
         {
            DBUG_RETURN(-1);
         }
   }

   path = (char *)storage_tool_research(execName, fileExt, strlen(execName) + strlen(fileExt));
   if (path == NULL)
   {
      DBUG_PRINT("xstore_check_partition", ("%s%s not found", execName, fileExt));
      DBUG_RETURN(-1);
   }

   ret = posix_spawn(&pid, path, NULL, NULL, spawn_args, NULL);
   if (ret != 0)
   {
      DBUG_PRINT("xstore_check_partition", ("Cannot spawn the new process, error = %ld", ret));
      STORAGE_FREE(path);
      DBUG_RETURN(-1);
   }
   else
   {
      /* This is the spawned process */
      Retpid = waitpid(pid, (int *)&status, 0);
      Retpid = Retpid; /* To avoid MISARA warning*/

      if (WIFEXITED(status))
      {
         DBUG_PRINT("xstore_check_partition", ("child exited, status = %ld", WEXITSTATUS(status)));
         if (WEXITSTATUS(status) != 0)
         {
            DBUG_PRINT("xstore_check_partition", \
                  ("Process %s for %s returns %ld", spawn_args[0], spawn_args[1], WEXITSTATUS(status)));
         }
      }
      else
      {
         DBUG_PRINT("xstore_check_partition", ("Unexpected status (0x%lx)", status));
      }
   }
   STORAGE_FREE(path);
   DBUG_RETURN(0);
}

