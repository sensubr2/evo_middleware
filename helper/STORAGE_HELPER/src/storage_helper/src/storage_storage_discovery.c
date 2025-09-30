/**
 * @file storage_storage_discovery.c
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
#define _LARGEFILE64_SOURCE
#include <sys/types.h>
#include <unistd.h>


/* posix headers */
#include <fcntl.h>
#include <unistd.h>
#if  defined(_STORAGE_LINUX)
 #include <limits.h>
 #endif
#include <stdlib.h>
#include <sys/stat.h>
#include <stropts.h>
#include <errno.h>
#if 0
#include <stdio.h> /*needed for sprintf*/
#endif
/* private include */
#include <storage_priv.h>
#if defined (_STORAGE_WIN32)
#include <private/stbsharddisk.h>
#include <storage_LongLong.h>
#endif

#if defined (_STORAGE_LINUX) || defined (_STORAGE_WIN32)
int32_t do_blkgetsize (int fd, uint32_t uBlkSectorSize, __storage_uint64_t * puBlkSize64);
#endif

#if !defined(_STORAGE_BSD)
/**
 * @brief Customised macro to copy max number of bytes from src to dest buffer
 */
#define storagestrcpymax(to, from, max) \
   do { \
      (to)[(max)-1] = '\0'; \
      strncpy((to), (from), (max)-1); \
   } while (0)

/**
 * @brief Customised macro to concatenate two strings
 */
#define storagestrcatmax(to, from, max) \
   do { \
      (to)[(max)-1] = '\0'; \
      strncat((to), (from), (max) - strlen((to))-1); \
   } while (0)

/**
 * @brief Max size of the Storage device path.
 */
#define STORAGE_MAX_PATH_SIZE 255
#if  defined(_STORAGE_LINUX)
#ifdef PATH_MAX
#define STORAGE_ABSOLUTE_PATH_SIZE PATH_MAX
#else
#define STORAGE_ABSOLUTE_PATH_SIZE 1024
/*We don't think size of returned symlink will be more than 1024 characters in real use case.*/
#endif
#endif

#define storagestrcpy(to, from)  strncpy((to), (from), sizeof(to)-1) /**< @brief Macro for  strncpy.*/
#define storagestrcat(to, from)  strncat((to), (from), sizeof(to) - strlen(to)-1) /**< @brief Macro for  strncat.*/

/*static functions*/
static listXStoreDeviceInfo * storage_remove_mass_storage_deviceinfo(listXStoreDeviceInfo * list);
static int32_t storage_insert_mass_storage_deviceinfo(listXStoreDeviceInfo * list);

#if !defined(_STORAGE_BSD)
#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
static int32_t                  storage_insert_sd_mmc_storage_deviceinfo(listXStoreDeviceInfo * list);
static listXStoreDeviceInfo    *storage_remove_sd_mmc_storage_deviceinfo(listXStoreDeviceInfo * list);
static int32_t                  storage_get_mmc_dev_name_from_partition_name(const char *name,char *pMmcDevname);
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */
#endif /* ! _STORAGE_BSD */

#if defined(_STORAGE_LINUX)
static int storage_get_name_from_path(const char *path, char *name, size_t len);
#endif 
#endif 

/*****************************************************************************/
/*** E X T E R N *************************************************************/ 
/*****************************************************************************/
extern listXStoreDeviceInfo * myListXStoreDeviceInfo;
extern int32_t g_storageHelperApiInit;
extern pthread_mutex_t * g_storageGlobalMutexLock ;

/*****************************************************************************/
/*** S T A T I C *************************************************************/ 
/*****************************************************************************/

/**
 * @brief List of Possible Storge devices connected to Box.
 * Note: Storage Helper supports only the following Storage Device Types -
 * Flash, NVRAM, Ram, Mas Storage
 */
#if defined (_STORAGE_BSD)
static char * devices_list[] = {
/*MSCQ712894:storage helper shouldn't use /dev/nds/flash0 for FLASH partition for SKIT
This is applicable for other projects also.*/
#if 0
   "/dev/nds/flash0",
#endif
#if defined(STORAGE_NVRAM_DEVICE_SUPPORTED) || defined(_USE_LEGACY_PLATFORM_CONFIG)
#ifdef _STORAGE_NVRAM_DEVICE_NAME
  _STORAGE_NVRAM_DEVICE_NAME,
#else
   "/dev/nds/nvram0",
#endif
#endif /* STORAGE_NVRAM_DEVICE_SUPPORTED || _USE_LEGACY_PLATFORM_CONFIG */
   NULL
};
#else   /* _STORAGE_LINUX or _STORAGE_CROSSNT or _STORAGE_WIN32 */
static char * devices_list[] = {
/*MSCQ712894:storage helper shouldn't use /dev/nds/flash0 for FLASH partition for SKIT
This is applicable for other projects also.*/
#if 0
   "/dev/nds/flash0",
#endif
#if defined (_STORAGE_LINUX_FLASH) 

#ifdef _STORAGE_FLASH_MTD_0
   DEV_MTD_BLOCK_0,
#endif
#ifdef _STORAGE_FLASH_MTD_1
   DEV_MTD_BLOCK_1,
#endif
#ifdef _STORAGE_FLASH_MTD_2
   DEV_MTD_BLOCK_2,
#endif
#ifdef _STORAGE_FLASH_MTD_3
   DEV_MTD_BLOCK_3,
#endif
#ifdef _STORAGE_FLASH_MTD_4
   DEV_MTD_BLOCK_4,
#endif
#ifdef _STORAGE_FLASH_MTD_5
   DEV_MTD_BLOCK_5,
#endif
#ifdef _STORAGE_FLASH_MTD_6
   DEV_MTD_BLOCK_6,
#endif
#ifdef _STORAGE_FLASH_MTD_7
   DEV_MTD_BLOCK_7,
#endif
#ifdef _STORAGE_FLASH_MTD_8
   DEV_MTD_BLOCK_8,
#endif
#ifdef _STORAGE_FLASH_MTD_9
   DEV_MTD_BLOCK_9,
#endif
/*MSCQ1503212 : Changing MTD configuration of platform DARWIN_SKY97425_BCM7425_LNUX_01*/
#ifdef _STORAGE_FLASH_MTD_11
   DEV_MTD_BLOCK_11,
#endif
#ifdef _STORAGE_FLASH_MTD_12
   DEV_MTD_BLOCK_12,
#endif
#ifdef _STORAGE_FLASH_MTD_13
   DEV_MTD_BLOCK_13,
#endif
#ifdef _STORAGE_FLASH_MTD_14
   DEV_MTD_BLOCK_14,
#endif
#ifdef _STORAGE_FLASH_MTD_15
   DEV_MTD_BLOCK_15,
#endif
#if defined(_STORAGE_FLASH_NAME) 
   _STORAGE_FLASH_NAME,
#endif 
#ifdef _STORAGE_FLASH_DEVICE_NAME
   _STORAGE_FLASH_DEVICE_NAME,
#endif 
#if defined (_STORAGE_SECONDARY_FLASH_NAME)
  _STORAGE_SECONDARY_FLASH_NAME,
#endif
#endif 
#if defined(STORAGE_NVRAM_DEVICE_SUPPORTED) || defined(_USE_LEGACY_PLATFORM_CONFIG)
#ifdef _STORAGE_NVRAM_DEVICE_NAME
  _STORAGE_NVRAM_DEVICE_NAME,
#else
   "/dev/nds/nvram0",
#endif
#endif /* STORAGE_NVRAM_DEVICE_SUPPORTED || _USE_LEGACY_PLATFORM_CONFIG */
   /*Projects are not accessing ram through storage helper.*/
#if 0   
   "/dev/ram",
#endif
   NULL
};

/**
 * @brief List of Possible Mass Storge devices connected to Box.
 */
static char * mass_storage_device_list[] = {
   "/dev/hda", "/dev/hdb", "/dev/hdc", "/dev/hdd",
   "/dev/sda", "/dev/sdb", "/dev/sdc", "/dev/sdd", "/dev/sde", "/dev/sdf", "/dev/sdg", "/dev/sdh",
   NULL
};

/**
 * @brief List of Possible SD and MMC Storge devices connected to Box.
 */
#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
/* NDS_MAX_DEV_LENGTH definition from common.h */
#if !defined(NDS_MAX_DEV_LENGTH)
#define NDS_MAX_DEV_LENGTH    (64U)
#endif /* NDS_MAX_DEV_LENGTH */

static char * sd_mmc_storage_device_list[] = {
                                               "/dev/mmcblk0","/dev/mmcblock0",
                                               "/dev/mmcblk1","/dev/mmcblock1",
                                               "/dev/mmcblk2","/dev/mmcblock2",
                                               "/dev/mmcblk3","/dev/mmcblock3",
                                               "/dev/mmcblk4","/dev/mmcblock4",
                                               "/dev/mmcblk5","/dev/mmcblock5",
                                               "/dev/mmcblk6","/dev/mmcblock6",
                                               "/dev/mmcblk7","/dev/mmcblock7",
                                               NULL
                                             };

#if defined(_STORAGE_NON_MBR_MMC_DEVICE_NAME) && defined(_STORAGE_NON_MBR_MMC_PARTITION_NAME)
static char * non_mbr_storage_device_list[] = { _STORAGE_NON_MBR_MMC_DEVICE_NAME, NULL };
static char * non_mbr_storage_partition_list[] = { _STORAGE_NON_MBR_MMC_PARTITION_NAME, NULL };

typedef struct storage_partition_name_to_type
{
    char        name[NDS_MAX_DEV_LENGTH];
    uint8_t     type;
    uint8_t     subtype; 
} storage_partition_name_t;

static storage_partition_name_t partition_type_list[] = {
                                                            {"EXT2",    XSTORE_FS_EXT_GENERIC,  STORAGE_FS_EXT2},
                                                            {"EXT3",    XSTORE_FS_EXT_GENERIC,  STORAGE_FS_EXT3},
                                                            {"EXT4",    XSTORE_FS_EXT_GENERIC,  STORAGE_FS_EXT4},
                                                            {"EXT",     XSTORE_FS_EXT_GENERIC,  STORAGE_FS_EXT2},
                                                            {"XTVFS",   XSTORE_FS_XTV,          STORAGE_FS_NON_EXT},
                                                            {"NFS",     XSTORE_FS_NFS,          STORAGE_FS_NON_EXT},
                                                            {"MHSBFS",  XSTORE_FS_MHSBFS,       STORAGE_FS_NON_EXT},
                                                            {"MHFFS",   XSTORE_FS_MHFFS,        STORAGE_FS_NON_EXT},
                                                            {"NVRAMFS", XSTORE_FS_MHNVRAMFS,    STORAGE_FS_NON_EXT},
                                                            {"MHPLUGFS",XSTORE_FS_MHPLUGFS,     STORAGE_FS_NON_EXT},
                                                            {"JFFS2",   XSTORE_FS_JFFS2,        STORAGE_FS_NON_EXT},
                                                            {"YAFFS",   XSTORE_FS_YAFFS,        STORAGE_FS_NON_EXT},
                                                            {"UBIFS",   XSTORE_FS_UBIFS,        STORAGE_FS_NON_EXT},
                                                            {"",        XSTORE_FS_BLANK,        STORAGE_FS_NON_EXT}
                                                        };

static int32_t storage_enumerate_non_mbr_device_partition(listXStoreDeviceInfo * list);                                          
#endif /* _STORAGE_NON_MBR_MMC_DEVICE_NAME && _STORAGE_NON_MBR_MMC_PARTITION_NAME */
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */
#endif

#if defined (_STORAGE_LINUX) || defined (_STORAGE_WIN32)

/**
 ******************************************************************
 * @brief Get the sector size 
 *
 * @param[in] fd - file descriptor of the device
 * @param[out] uBlkSectorSize - sector size as 32 bit value
 * @param[out] puBlkSize64 - sector size as 64 bit value
 * @return 0/-1 on success/fail
 ******************************************************************
 */
int32_t do_blkgetsize (int fd, uint32_t uBlkSectorSize, __storage_uint64_t * puBlkSize64)
{
   int ret;
#if ! defined (BLKGETSIZE64)
   uint32_t blkSize32 = 0;
#endif

   __storage_uint64_t blkSectorSize64;

   DBUG_ENTER("do_blkgetsize");

#if defined BLKGETSIZE64

#if defined (_STORAGE_LINUX_STB) || defined (_STORAGE_WIN32)
   ret = ioctl(fd, BLKGETSIZE64, puBlkSize64); /* result in bytes */
   if (ret < 0)
   {
      DBUG_PRINT("do_blkgetsize", ("BLKGETSIZE64 failed"));
      DBUG_RETURN(-1);
   }
#endif

   /* convert 32bits to 64bits */
   blkSectorSize64 = u32_to_xuint64_t(0U, uBlkSectorSize);

   /* convert sector count in bytes to sector count in sector */
   *puBlkSize64= xuint64_t_div(puBlkSize64, &blkSectorSize64);

   DBUG_RETURN(0);

#else

   ret = ioctl(fd, BLKGETSIZE, &blkSize32);
   if (ret < 0)
   {
      DBUG_PRINT("do_blkgetsize", ("BLKGETSIZE failed"));
      DBUG_RETURN(-1);
   }
   /* convert unsigned 32bits to unsigned 64bits */
   *puBlkSize64 = storage_uint2ull(blkSize32);

   DBUG_RETURN(0);

#endif /*BLKGETSIZE64*/
}

#endif /*_STORAGE_LINUX || _STORAGE_WIN32*/

/**
 ******************************************************************
 *
 * @brief It opens all connected devices and creats a device list with
 * device and partition information. Device and partition info for flash,
 * nvram and Ram devices are added into the global list.Then Device
 * and Partition info for Mass storage devices are added into the list.
 *
 *
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t storage_devices_management_init(void)
{
   int fd;
   int32_t iter, ret;

   /*  struct stat stat_buf; */
   XStoreDeviceInfo * pXStoreDeviceInfo = NULL;

   DBUG_ENTER("storage_devices_management_init");

   iter = 0;
   while (devices_list[iter] != NULL) /* Go through list of device files of Storage Device types
                                         flash, NVRAM, Ram. */
   {
      fd = open(devices_list[iter], O_RDWR); /* Try to open the device, if success get following device information.*/
      if (fd >= 0)
      {
         DBUG_PRINT("storage_devices_management_init", (" device [%s] is available", devices_list[iter]));

         pXStoreDeviceInfo = (XStoreDeviceInfo *)STORAGE_MALLOC(sizeof(XStoreDeviceInfo));
         if (pXStoreDeviceInfo == NULL)
         {
            DBUG_PRINT("storage_devices_management_init", ("malloc() failed, errno = %d", errno));
            close(fd);
            set_errno(ENOMEM);
            DBUG_RETURN(-1);
         }
         DBUG_PRINT_MEM("storage_devices_management_init", pXStoreDeviceInfo);
         memset(pXStoreDeviceInfo, 0, sizeof(XStoreDeviceInfo));

         /* Add Device Name */
         pXStoreDeviceInfo->device.name = (char *)STORAGE_MALLOC(strlen(devices_list[iter]) + 1U);
         if (pXStoreDeviceInfo->device.name == NULL)
         {
            DBUG_PRINT("storage_devices_management_init", ("malloc() failed, errno = %d", errno));
            STORAGE_FREE( pXStoreDeviceInfo  );
            pXStoreDeviceInfo  = NULL;   
            close(fd);
            set_errno(ENOMEM);
            DBUG_RETURN(-1);
         }
         DBUG_PRINT_MEM("storage_devices_management_init", pXStoreDeviceInfo->device.name);
         memset(pXStoreDeviceInfo->device.name, 0, strlen(devices_list[iter]) + 1U);
#if 0
         sprintf(pXStoreDeviceInfo->device.name, devices_list[iter]);
#else
         memcpy(pXStoreDeviceInfo->device.name,devices_list[iter],strlen(devices_list[iter]));
#endif
         pXStoreDeviceInfo->device.length = (uint32_t)strlen(devices_list[iter]) + 1U;

         /*Changed for WP212 - Check this */
         /*ret = stat(devices_list[iter], &stat_buf);
           if (ret < 0)
           {
           DBUG_PRINT("storage_devices_management_init", ("stat() failed, errno = %d", errno));

           STORAGE_FREE( pXStoreDeviceInfo->device.name );
           pXStoreDeviceInfo->device.name = NULL;   
           STORAGE_FREE( pXStoreDeviceInfo  );
           pXStoreDeviceInfo  = NULL;   
           close(fd);

           DBUG_RETURN(-1);
           }*/

         /* Add Device Size */
         ret = 0;
         if( !strncmp(devices_list[iter],"/dev/nds/flash0",strlen("/dev/nds/flash0")))
         {
             ret = 1; /* ret = 1 means that we need to add the device size for this device */
         }
         
#if defined (_STORAGE_LINUX_FLASH)              
#if defined (_STORAGE_FLASH_NAME) 
         else if(!strncmp(devices_list[iter], _STORAGE_FLASH_NAME, strlen(_STORAGE_FLASH_NAME)))
         {
             ret = 1; /* ret = 1 means that we need to add the device size for this device */
         }
#endif
#if defined (_STORAGE_FLASH_DEVICE_NAME) 
         else if(!strncmp(devices_list[iter], _STORAGE_FLASH_DEVICE_NAME, strlen(_STORAGE_FLASH_DEVICE_NAME)))
         {
             ret = 1; /* ret = 1 means that we need to add the device size for this device */
         }
#endif
#if defined (_STORAGE_SECONDARY_FLASH_NAME) 
         else if(!strncmp(devices_list[iter], _STORAGE_SECONDARY_FLASH_NAME, strlen(_STORAGE_SECONDARY_FLASH_NAME))) 
         {
             ret = 1; /* ret = 1 means that we need to add the device size for this device */
         }
#else
         else if(!strncmp(devices_list[iter], DEV_MTD_BLOCK, strlen(DEV_MTD_BLOCK))) 	       
         {
             ret = 1; /* ret = 1 means that we need to add the device size for this device */
         }
#endif               
#endif
         else
         {
             ret = 0;
         }

         if(ret)
         {
            pXStoreDeviceInfo->deviceType = XSTORE_STORAGE_TYPE_FLASH;
            pXStoreDeviceInfo->features |= XSTORE_DEVICE_NOT_PARTITIONABLE;
            pXStoreDeviceInfo->sectorSize = 1U;

#if defined (_STORAGE_BSD)
            {
               struct CDI_flash_ioctl_param_t FlashParam;
               uint32_t flashSize = 0, flashIter;

               /* get the FLASH size */
               memset(&FlashParam, 0, sizeof(struct CDI_flash_ioctl_param_t));
               FlashParam.cmd = FLASH_INFO;
               ret = ioctl(fd, IOCFLASH, &FlashParam);
               if (ret != 0)
               {
                  DBUG_PRINT("storage_devices_management_init", ("ioctl() for IOCFLASH failed\n"));

                  STORAGE_FREE( pXStoreDeviceInfo->device.name );
                  pXStoreDeviceInfo->device.name = NULL;   
                  STORAGE_FREE( pXStoreDeviceInfo  );
                  pXStoreDeviceInfo  = NULL;   
                  close(fd);
                  iter++;
                  continue;
               }
               for (flashIter = 0 ; flashIter < FlashParam.u.param.nb_grp ; flashIter++)
               {
                  flashSize += FlashParam.u.param.list[flashIter].nb_seg * FlashParam.u.param.list[flashIter].size;
               }
               /* convert unsigned-32bits to signed-64bits */
               pXStoreDeviceInfo->sectorCount = i32_to_xint64_t (0, flashSize);
            }
#elif defined (_STORAGE_WIN32) || defined (_STORAGE_CROSSNT) || defined (_STORAGE_LINUX_FLASH)
            ret = lseek(fd, 0, SEEK_END);
            if(ret<0)
            {
#if defined(_STORAGE_LINUX_FLASH)
               xint64_t offset64;
               DBUG_PRINT("storage_devices_management_init", ("lseek() for flash failed. errno = %d, trying with lseek64\n",errno));
               offset64 = lseek64(fd,0,SEEK_END);
               if(offset64<0)
               {
                  DBUG_PRINT("storage_devices_management_init", ("lseek64() for flash failed. errno = %d\n",errno));
                  STORAGE_FREE( pXStoreDeviceInfo->device.name );
                  pXStoreDeviceInfo->device.name = NULL;   
                  STORAGE_FREE( pXStoreDeviceInfo  );
                  pXStoreDeviceInfo  = NULL;   
                  close(fd);
                  iter++;
                  continue;
              }
               DBUG_PRINT("storage_devices_management_init", ("lseek64() success\n"));
               pXStoreDeviceInfo->sectorCount = offset64;
#endif
            }
            else
            {
               pXStoreDeviceInfo->sectorCount = i32_to_xint64_t(0, (uint32_t)ret);
            }
#endif
         }
		 #ifdef _STORAGE_NVRAM_DEVICE_NAME
         else if (0 == strncmp(devices_list[iter], _STORAGE_NVRAM_DEVICE_NAME, strlen(_STORAGE_NVRAM_DEVICE_NAME)))
		 #else
		 else if (0 == strncmp(devices_list[iter], "/dev/nds/nvram0", strlen("/dev/nds/nvram0")))
		 #endif
         {
            pXStoreDeviceInfo->deviceType = XSTORE_STORAGE_TYPE_NVRAM;
            pXStoreDeviceInfo->features |= XSTORE_DEVICE_NOT_PARTITIONABLE;
            pXStoreDeviceInfo->sectorSize = 1U;

            /* get the NVRAM size */
            /* lseek is used instead of xseek which fails */
            ret = lseek(fd, 0, SEEK_END);
            if (ret < 0)
            {
               DBUG_PRINT("storage_devices_management_init", ("lseek() for nvram failed. errno = %d\n",errno));

               STORAGE_FREE( pXStoreDeviceInfo->device.name );
               pXStoreDeviceInfo->device.name = NULL;   
               STORAGE_FREE( pXStoreDeviceInfo  );
               pXStoreDeviceInfo  = NULL;   
               close(fd);
               iter++;
               continue;
            }
            /* else ret >= 0 */
            /* convert signed-32bits to signed-64bits */
            pXStoreDeviceInfo->sectorCount = i32_to_xint64_t (0, (uint32_t)ret);
         }
         else
        {
            DBUG_PRINT("storage_devices_management_init", ("No Device Type for device\n",devices_list[iter]));
            STORAGE_FREE( pXStoreDeviceInfo->device.name );
            pXStoreDeviceInfo->device.name = NULL;   
            STORAGE_FREE( pXStoreDeviceInfo  );
            pXStoreDeviceInfo  = NULL;   
            close(fd);
            iter++;
            continue;            
        }

         /* Add Device Power State */
         /* by default XSTORE_POWER_NORMAL, power management is not yet implemented */
         pXStoreDeviceInfo->powerState = XSTORE_POWER_NORMAL;

         /* Add the Device Information into the Global Device List */
         myListXStoreDeviceInfo = listXStoreDeviceInfo_insert_end(myListXStoreDeviceInfo, pXStoreDeviceInfo);
         /*Changed for WP212*/
         if(!myListXStoreDeviceInfo ){
            DBUG_PRINT("storage_devices_management_init", ("listXStoreDeviceInfo_insert_end failed(returned NULL)\n"));
            STORAGE_FREE( pXStoreDeviceInfo->device.name );
            pXStoreDeviceInfo->device.name = NULL;   
            STORAGE_FREE( pXStoreDeviceInfo  );
            pXStoreDeviceInfo  = NULL;   
            close(fd);
            set_errno(ENOMEM);
            DBUG_RETURN(-1);
         }
         close(fd);

         /* Add Dummy partition information for this device into the list */
         ret = storage_partitions_management_update(pXStoreDeviceInfo);
         if (ret < 0)
         {
            DBUG_PRINT("storage_devices_management_init", 
                  ("storage_partitions_management_update() failed errno = %d", errno));
            if(get_errno() == ENOMEM)
            {
                DBUG_RETURN(-1);
            }
         }
      }
      else
      {
         DBUG_PRINT("storage_devices_management_init", \
               ("Could not open the device (%s). Possibly the device is not present (errno = %d).", devices_list[iter], errno));
      }
      iter++;
   }

#if !defined(_STORAGE_BSD)  
#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
#if defined(_STORAGE_NON_MBR_MMC_DEVICE_NAME) && defined(_STORAGE_NON_MBR_MMC_PARTITION_NAME)
   /* All the non-mbr partition name are treated as a device name with only one partition */
   ret = storage_enumerate_non_mbr_device_partition( myListXStoreDeviceInfo );
   if ( ret < 0 )
   {
      DBUG_PRINT("storage_devices_management_init", ("storage_enumerate_non_mbr_device_partition failed"));
      DBUG_RETURN(-1);
   }
#endif /* _STORAGE_NON_MBR_MMC_DEVICE_NAME && _STORAGE_NON_MBR_MMC_PARTITION_NAME */

   /* Add all SD/MMC devices into the list */
   ret = storage_insert_sd_mmc_storage_deviceinfo( myListXStoreDeviceInfo );
   if ( ret < 0 )
   {
      DBUG_PRINT("storage_devices_management_init", ("storage_insert_sd_mmc_storage_deviceinfo failed"));
      DBUG_RETURN(-1);
   }
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */

   /* Insert mass storage device information*/
   ret = storage_insert_mass_storage_deviceinfo( myListXStoreDeviceInfo );
   if ( ret < 0 )
   {
      DBUG_PRINT("storage_devices_management_init", ("storage_insert_mass_storage_deviceinfo failed"));
      DBUG_RETURN(-1);
   }
#endif 

   DBUG_RETURN(0);
}
/*****************************************************************************/
/*** P U B L I C  I N T E R F A C E ******************************************/ 
/*****************************************************************************/
/**
 ******************************************************************
 * @brief Returns the number of local storage devices
 * attached to the system. It deletes all the Mass Storge Devices info 
 * from existing global device list and again adds back the Mass Storage
 * Devices info into the list.Whenever a new Mass Storage device is 
 * connected or existing Mass Storage device is removed, this function
 * needs to be called.
 *
 * @param[out] numDrives - The number of local storage devices
 * accessible to the STB
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_get_num_devices(
      uint32_t * const numDrives
      )
{
   int32_t  ret;

   DBUG_ENTER("xstore_get_num_devices");

   if (g_storageHelperApiInit != 1)
   {
      DBUG_PRINT("xstore_get_num_devices", ("Storage Helper API has not been initialised"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }
   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

#if !defined(_STORAGE_BSD)
   /*Remove all existing Mass storage devices from the list*/
   myListXStoreDeviceInfo = storage_remove_mass_storage_deviceinfo(myListXStoreDeviceInfo);

#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
   /* Remove all existing SD/MMC storage devices from the list*/
   myListXStoreDeviceInfo = storage_remove_sd_mmc_storage_deviceinfo(myListXStoreDeviceInfo);
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */

   /*Add all mass storage devices into the list*/
   ret = storage_insert_mass_storage_deviceinfo( myListXStoreDeviceInfo );
   if (ret < 0)
   {
      DBUG_PRINT("xstore_get_num_devices", ("Insert mass storage device info failed"));
      DBUG_RETURN(-1);
   }

#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
   /* Add all SD/MMC devices into the list */
   ret = storage_insert_sd_mmc_storage_deviceinfo( myListXStoreDeviceInfo );
   if ( ret < 0 )
   {
      DBUG_PRINT("storage_devices_management_init", ("storage_insert_sd_mmc_storage_deviceinfo failed"));
      DBUG_RETURN(-1);
   }
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */
#endif

   /*Count the number of Devices in the list*/
   *numDrives = listXStoreDeviceInfo_getSize(myListXStoreDeviceInfo);

   DBUG_PRINT("xstore_get_num_devices", ("INFO## OUTPUT## Number of Devices discovered:[%lu]", *numDrives ));

   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   DBUG_RETURN(0);
}

/**
 ******************************************************************
 *  @brief Returns the details associated with a particular storage device,
 *  specified by a device index. Searches the list by index and 
 *  retrieves the device info.
 *
 *
 * @param[in] deviceNumber - index in the list
 * @param[out] deviceInfo - returned device info
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_get_device_info_by_num(
      const uint32_t deviceNumber,
      XStoreDeviceInfo * const deviceInfo
      )
{
   int32_t ret = 0;
   XStoreDeviceInfo * pXStoreDeviceInfo = NULL;

   DBUG_ENTER("xstore_get_device_info_by_num");

   if (g_storageHelperApiInit != 1)
   {
      DBUG_PRINT("xstore_get_device_info_by_num", ("Storage Helper API has not been initialised"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   if ((deviceInfo == NULL) || (deviceInfo->device.name == NULL))
   {
      DBUG_PRINT("xstore_get_device_info_by_num", ("memory for deviceInfo is not allocated"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   /*Search the list by index and retrieve the corresponding device info*/
   pXStoreDeviceInfo = listXStoreDeviceInfo_findElemByNum(myListXStoreDeviceInfo, deviceNumber);
   if (pXStoreDeviceInfo == NULL)
   {
      DBUG_PRINT("xstore_get_device_info_by_num", ("deviceNumber invalid"));
      set_errno(ENODEV);
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

      DBUG_RETURN(-1);
   }

   deviceInfo->sectorCount   = pXStoreDeviceInfo->sectorCount;
   strcpy(deviceInfo->device.name, pXStoreDeviceInfo->device.name);
   deviceInfo->device.length = pXStoreDeviceInfo->device.length;
   deviceInfo->sectorSize    = pXStoreDeviceInfo->sectorSize;
   deviceInfo->deviceType    = pXStoreDeviceInfo->deviceType;
   deviceInfo->features      = pXStoreDeviceInfo->features;
   deviceInfo->powerState    = pXStoreDeviceInfo->powerState;


   DBUG_PRINT("xstore_get_device_info_by_num", ("INFO##    INPUT## Info of Device num[%lu] is required", deviceNumber));
   DBUG_PRINT("xstore_get_device_info_by_num", ("INFO## OUTPUT## Device Info:")); 
   /*Display the device info.*/
   Display_XStoreDeviceInfo (deviceInfo);

   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */


   DBUG_RETURN(0);
}

/**
 ******************************************************************
 *
 *  @brief Returns the details associated with a particular storage 
 *  device, specified by a device name
 *
 * @param[in] device - device name for searching
 * @param[out] deviceInfo - returned device info 
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_get_device_info_by_name(
      const DeviceName device,
      XStoreDeviceInfo * const deviceInfo
      )
{
   int32_t ret =0;
   XStoreDeviceInfo * pXStoreDeviceInfo = NULL;

   DBUG_ENTER("xstore_get_device_info_by_name");

   if (g_storageHelperApiInit != 1)
   {
      DBUG_PRINT("xstore_get_device_info_by_name", ("Storage Helper API has not been initialised"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   if ((deviceInfo == NULL) || (deviceInfo->device.name == NULL))
   {
      DBUG_PRINT("xstore_get_device_info_by_name", ("memory for deviceInfo is not allocated"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   /*Search the list by device name and retrieve the corresponding device info*/
   pXStoreDeviceInfo = listXStoreDeviceInfo_findElemByName(myListXStoreDeviceInfo, device);
   if (pXStoreDeviceInfo == NULL)
   {
      DBUG_PRINT("xstore_get_device_info_by_name", ("no such device"));
      set_errno(ENODEV);
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */


      DBUG_RETURN(-1);
   }

   deviceInfo->sectorCount   = pXStoreDeviceInfo->sectorCount;
   strcpy(deviceInfo->device.name, pXStoreDeviceInfo->device.name);
   deviceInfo->device.length = pXStoreDeviceInfo->device.length;
   deviceInfo->sectorSize    = pXStoreDeviceInfo->sectorSize;
   deviceInfo->deviceType    = pXStoreDeviceInfo->deviceType;
   deviceInfo->features      = pXStoreDeviceInfo->features;
   deviceInfo->powerState    = pXStoreDeviceInfo->powerState;

   DBUG_PRINT("xstore_get_device_info_by_name", ("INFO##    INPUT## Info of device name[%s] is required", device.name));
   DBUG_PRINT("xstore_get_device_info_by_name", ("INFO## OUTPUT## Device info:"));
   /*Display the device info.*/
   Display_XStoreDeviceInfo (deviceInfo);

   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */


   DBUG_RETURN(0);
}

/**
 ******************************************************************
 *
 * @brief Gets the number of partitions
 * for a specified storage device. Removes the existing partition list
 * for the device nad recreates the partition list for the device. 
 * Whenever partition info changed (create/delete), this function needs
 * to be called to maintain the updated partition info in the list.
 *
 *
 * @param[in] device - device name for searching
 * @param[out] numPartitions - number of partitions in the device
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int xstore_get_num_partitions(
      const DeviceName device,
      uint32_t * const numPartitions
      )
{
   int32_t ret = 0; 
   XStoreDeviceInfo * pXStoreDeviceInfo = NULL;

   DBUG_ENTER("xstore_get_num_partitions");

   if (g_storageHelperApiInit != 1)
   {
      DBUG_PRINT("xstore_get_num_partitions", ("Storage Helper API has not been initialised"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   /* Get device info from the list, specified by a device name*/
   pXStoreDeviceInfo = listXStoreDeviceInfo_findElemByName(myListXStoreDeviceInfo, device);
   if (pXStoreDeviceInfo == NULL)
   {
      DBUG_PRINT("xstore_get_num_partitions", ("no such device name[%s] len[%d]",device.name, device.length));
      set_errno(ENODEV);
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */


      DBUG_RETURN(-1);
   }

   /* Before updating the latest partition info list,             */
   /* we have to delete the partition info list linked to the device  */
   {
      myListXStoreDeviceInfo = listXStorePartitonInfo_delete(myListXStoreDeviceInfo, pXStoreDeviceInfo );

      /* Then update the partition list */
      ret = storage_partitions_management_update(pXStoreDeviceInfo);
      if (ret < 0)
      {
         DBUG_PRINT("xstore_get_num_partitions", ("storage_partitions_management_update() failed"));
      }
   }

   /*Count size of the list, which gives umber of partitions.*/
   *numPartitions = listXStorePartitonInfo_getSize(myListXStoreDeviceInfo, pXStoreDeviceInfo);

   DBUG_PRINT("xstore_get_num_partitions", ("INFO##    INPUT## Number of partitions for the Device Name:[%s] is required", device.name));
   DBUG_PRINT("xstore_get_num_partitions", ("INFO## OUTPUT## Number of Partitions:[%lu]", *numPartitions));

   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   DBUG_RETURN(0);
}

/**
 ******************************************************************
 *
 * @brief Retrieves the partition information for a given partition
 * on a given storage device.
 * Reads this information from the partition info list whcih is already
 * created.
 *
 * @param[in] device - name of the device on which partition info is requested
 * @param[in] partitionNumber - partition number(index in the partition list)
 *            for which partition info requested
 * @param[out] partitionInfo - returned partition info
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_get_partition_info(
      const DeviceName device,
      const uint32_t partitionNumber,
      XStorePartitionInfo * const partitionInfo
      )
{
   int32_t  ret = 0;
#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
   uint8_t  numPartitions,
            iter;
   char     *partitionNumStr = NULL;
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */
   XStoreDeviceInfo * pXStoreDeviceInfo = NULL;
   XStorePartitionInfo * pXStorePartitionInfo = NULL;

   DBUG_ENTER("xstore_get_partition_info");

   if (g_storageHelperApiInit != 1)
   {
      DBUG_PRINT("xstore_get_partition_info", ("Storage Helper API has not been initialised"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   if ((partitionInfo == NULL) || (partitionInfo->device.name == NULL))
   {
      DBUG_PRINT("xstore_get_partition_info", ("memory for partitionInfo is not allocated"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   /* Get device info from the list, specified by a device name*/
   pXStoreDeviceInfo = listXStoreDeviceInfo_findElemByName(myListXStoreDeviceInfo, device);
   if (pXStoreDeviceInfo == NULL)
   {
      DBUG_PRINT("xstore_get_partition_info", ("no such device"));
      set_errno(ENODEV);
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */


      DBUG_RETURN(-1);
   }

#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
   if(strstr(device.name, "/dev/mmc"))
   {
        /*Count size of the list, which gives umber of partitions.*/
        numPartitions = listXStorePartitonInfo_getSize(myListXStoreDeviceInfo, pXStoreDeviceInfo);
        for (iter = 0 ; iter < numPartitions ; iter++)
        {
            pXStorePartitionInfo = listXStorePartitionInfo_findElemByNum(myListXStoreDeviceInfo, pXStoreDeviceInfo, iter);
            if((pXStorePartitionInfo != NULL) && (NULL != pXStorePartitionInfo->device.name))
            {
                /* 
                 * Locating "p" to find-out partition number, because all the MMC block 
                 * partition format /dev/mmcblkXpY: X- Device instance and Y- Patition Instance
                 */
                partitionNumStr = strstr(pXStorePartitionInfo->device.name,"p");
                if(partitionNumStr != NULL)
                {
                    DBUG_PRINT("xstore_get_partition_info", ("Search DevName[%s] PartName[%s] PartNum[%s]",
                                    device.name,pXStorePartitionInfo->device.name, 
                                    (partitionNumStr +1)));
                    
                    if(partitionNumber == (uint32_t)atoi(partitionNumStr +1))
                    {
                        DBUG_PRINT("xstore_get_partition_info", ("Found DevName[%s] PartName[%s] PartNum[%d]",
                                    device.name,pXStorePartitionInfo->device.name, partitionNumber));
                        break;
                    }
                }
                else
                {
                    DBUG_PRINT("xstore_get_partition_info",("ERROR: DevName[%s] PartName[%s] Failed to find partition number!",
                                    device.name,pXStorePartitionInfo->device.name));
                    /* Set partition info as a NULL, since unable to find partition number */
                    pXStorePartitionInfo = NULL;
                }
            }
        }
   }
   else
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */
   {
       pXStorePartitionInfo = listXStorePartitionInfo_findElemByNum(myListXStoreDeviceInfo, pXStoreDeviceInfo, partitionNumber);
   }

   if (pXStorePartitionInfo == NULL)
   {
      DBUG_PRINT("xstore_get_partition_info", ("partitionNumber invalid DevName[%s] PartName[%s] PartNum[%d]",
                    device.name,pXStoreDeviceInfo->device.name, partitionNumber));
      set_errno(ENODEV);
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */


      DBUG_RETURN(-1);
   }
   
   partitionInfo->startSector   = pXStorePartitionInfo->startSector;
   partitionInfo->numSectors    = pXStorePartitionInfo->numSectors;
   strncpy(partitionInfo->device.name, pXStorePartitionInfo->device.name, (size_t)pXStorePartitionInfo->device.length);
   partitionInfo->device.length = pXStorePartitionInfo->device.length;
   partitionInfo->features      = pXStorePartitionInfo->features;
   partitionInfo->type          = pXStorePartitionInfo->type;

   DBUG_PRINT("xstore_get_partition_info", \
         ("INFO##    INPUT## Partition Info of Partition number[%lu] of the Device Name:[%s] is required", \
          partitionNumber, device.name));
   DBUG_PRINT("xstore_get_partition_info", ("INFO## OUTPUT## Partition Info:"));
   Display_XStorePartitionInfo (partitionInfo);

   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */


   DBUG_RETURN(0);
}

int32_t xstore_get_device_geometry(
      const DeviceName  device,
      XStoreDeviceGeometry * const geometry
      )
{
   int32_t ret = 0; 
   int32_t fd  = 0;
   struct  hd_geometry diskGeometry = {0};

   DBUG_ENTER("xstore_get_device_geometry");

   if (g_storageHelperApiInit != 1)
   {
      DBUG_PRINT("xstore_get_device_geometry", ("Storage Helper API has not been initialised"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   DBUG_PRINT("xstore_get_device_geometry", ("deviceName %s", device.name));

#if defined (_STORAGE_LINUX) || defined (_STORAGE_WIN32)   
   
   fd = open(device.name, O_RDWR);
   if (fd < 0)
   {
      DBUG_PRINT("xstore_get_device_geometry", ("open() failed, errno = %d", errno));
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */
      DBUG_RETURN(-1);
   }

   DBUG_PRINT("xstore_get_device_geometry", ("HDIO_GETGEO ioctl()"));
   ret = ioctl(fd, HDIO_GETGEO, &diskGeometry);

   if (ret < 0)
   {
      DBUG_PRINT("xstore_get_device_geometry", ("ioctl() for request=HDIO_GETGEO failed, errno = %d", errno));
      close(fd);
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */
      DBUG_RETURN(-1);
   }

   DBUG_PRINT("xstore_get_device_geometry", ("heads = %u, sectors = %u, cylinders = %u, start = %u",
      diskGeometry.heads,diskGeometry.sectors,diskGeometry.cylinders,diskGeometry.start));

   geometry->heads = diskGeometry.heads;
   geometry->sectors = diskGeometry.sectors;
   geometry->cylinders = diskGeometry.cylinders;

#endif   

   close(fd);
   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   DBUG_RETURN(0);

}

#if !defined(_STORAGE_BSD)

/**
 ******************************************************************
 * @brief Device and Partition info for all Mass storage devices are
 * added into the list.
 *
 *
 * @param list - Gloabl device list
 *
 * @return 0/-1 on success/fail
 *
 ******************************************************************* 
 */ 
static int32_t storage_insert_mass_storage_deviceinfo(listXStoreDeviceInfo * list)
{
   int         fd;   
   int         ret = -1;
   int         iter;
   XStoreDeviceInfo * pXStoreDeviceInfo = NULL;

   DBUG_ENTER("storage_insert_mass_storage_deviceinfo");

   iter = 0;
   while (  mass_storage_device_list[iter] != NULL ) 
   {
      fd = open(mass_storage_device_list[iter], O_RDWR); /*Open Mass Storage Device.*/
      if (  fd >= 0 ) 
      {
         /* Removable device is available */
         DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
               ("Mass storage device [%s] is available",  mass_storage_device_list[iter] ));

         pXStoreDeviceInfo = (XStoreDeviceInfo *)STORAGE_MALLOC(sizeof(XStoreDeviceInfo));
         if (pXStoreDeviceInfo == NULL)
         {
            DBUG_PRINT("storage_insert_mass_storage_deviceinfo", ("malloc() failed, errno = %d", errno));
            set_errno(ENOMEM);
            close(fd);      
            DBUG_RETURN(-1);
         }
         DBUG_PRINT_MEM("storage_insert_mass_storage_deviceinfo", pXStoreDeviceInfo);

         /*Add Device info*/
         memset(pXStoreDeviceInfo, 0, sizeof(XStoreDeviceInfo));
         pXStoreDeviceInfo->device.name = (char *)STORAGE_MALLOC(strlen(mass_storage_device_list[iter]) + 1U);
         if (pXStoreDeviceInfo->device.name == NULL)
         {
            DBUG_PRINT("storage_insert_mass_storage_deviceinfo", ("malloc() failed, errno = %d", errno));
            STORAGE_FREE(pXStoreDeviceInfo);
            pXStoreDeviceInfo  = NULL;   
            set_errno(ENOMEM);
            close(fd);
            DBUG_RETURN(-1);
         }
         DBUG_PRINT_MEM("storage_insert_mass_storage_deviceinfo", pXStoreDeviceInfo->device.name);

         /*Add device name*/
         memset(pXStoreDeviceInfo->device.name, 0, strlen(mass_storage_device_list[iter]) + 1U);
#if 0
         sprintf(pXStoreDeviceInfo->device.name, mass_storage_device_list[iter]);
#else
         memcpy(pXStoreDeviceInfo->device.name,mass_storage_device_list[iter],strlen(mass_storage_device_list[iter]));
#endif

         pXStoreDeviceInfo->device.length = strlen(mass_storage_device_list[iter]) + 1U;

#if  defined(_STORAGE_LINUX)
         {
            char     path[STORAGE_MAX_PATH_SIZE]={0};
            char     *linkpath = NULL; 			
            char     pathname[STORAGE_MAX_PATH_SIZE]={0}; 	 

            pXStoreDeviceInfo->deviceType = XSTORE_STORAGE_TYPE_MASS_STORAGE;

            linkpath = (char *)STORAGE_MALLOC(STORAGE_ABSOLUTE_PATH_SIZE);
            if (linkpath == NULL)
            {
                  DBUG_PRINT("storage_insert_mass_storage_deviceinfo", ("malloc() failed, errno = %d", errno));
                  STORAGE_FREE(pXStoreDeviceInfo->device.name);
                  pXStoreDeviceInfo->device.name  = NULL;   
                  STORAGE_FREE(pXStoreDeviceInfo);
                  pXStoreDeviceInfo  = NULL;   
                  close(fd);
                  set_errno(ENOMEM);
                  DBUG_RETURN(-1);
            }		 
            DBUG_PRINT_MEM("storage_devices_management_init", linkpath)

            memset(linkpath, 0, STORAGE_ABSOLUTE_PATH_SIZE);

            /*If a device is physically present,It will have an entry in sys file system.*/
            storage_get_name_from_path ( mass_storage_device_list[iter], pathname, STORAGE_MAX_PATH_SIZE);

            storagestrcpy(path,"/sys/block/");
            storagestrcat(path,pathname);
            storagestrcat(path,"/device");

            /*Get the abolute path of the device for sysfs entry*/
	     if(NULL != realpath(path, linkpath))		 
            {
               char * substring;

               DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
                     ("Absolute path of the device found.  device:[%s]  sysfs path:[%s] Absolute path:[%s]", \
                     mass_storage_device_list[iter],path, linkpath));

               /*Verify if the deive is of type USB. If it is a USB device then it is a removable device otherwise it is an internal device.*/
               substring = strstr(linkpath, "usb");
               if (substring)
               {
                  DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
			("USB device. Removable and SCSI Passthrough flags are set."));
                  pXStoreDeviceInfo->features = XSTORE_DEVICE_FEATURE_REMOVABLE
                     | XSTORE_DEVICE_FEATURE_SCSI_PASSTHROUGH; 
                  /*SCSI Passthrough is applicable for only USB devices.*/
				  
                  /*CQ744467: storage helper shouldn't enumerate USB mass storage devices  if the project doesnt support USB*/				  
#if !defined(_STORAGE_USB_DEVICES_SUPPORTED)
                  DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
			("Device is a USB device. But _STORAGE_USB_DEVICES_SUPPORTED is not defined,"  \
			" so not enumerating USB mass storage device."));	
                  STORAGE_FREE(pXStoreDeviceInfo->device.name);
                  STORAGE_FREE(pXStoreDeviceInfo);
                  STORAGE_FREE(linkpath);					  
                  close(fd);
                  iter++;
                  continue; 
#endif	
               }
               else
               {
                  DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
			("NON-USB device. ATA Passthrough flag set."));
             
                  pXStoreDeviceInfo->features = XSTORE_DEVICE_FEATURE_ATA_PASSTHROUGH
                     | XSTORE_DEVICE_FEATURE_POWER_IDLE 
                     | XSTORE_DEVICE_FEATURE_POWER_STANDBY; 
#ifdef _STORAGE_ESATA_DEVICES_SUPPORTED 
                  /*If project supports ESATA, then this internal Mass Storage Device is considered as Removable device.*/
                  pXStoreDeviceInfo->features |= XSTORE_DEVICE_FEATURE_REMOVABLE; 
                   DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
			("PVR_EXTERNAL_DISK defined. Removable Flag is set.  The connected device [%s] is a ESATA device.",mass_storage_device_list[iter]));
#elif defined (_STORAGE_ESATA_PORT)
                  substring = strstr(linkpath, _STORAGE_ESATA_PORT);
                  if (substring)
                  {
                     DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
                     ("ESATA port(%s) defined. Removable flag set for this ESATA.",_STORAGE_ESATA_PORT));
                     pXStoreDeviceInfo->features |= XSTORE_DEVICE_FEATURE_REMOVABLE; 					    
                  }
#endif
               }  
            }
            else
            {
               /*If no sysfs entry for the device is found, ignore this device and
                 continue with the next device.*/                
               DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
                     ("realpath failed for device: [%s] sysfs path :[%s] , errno = %d", \
                     mass_storage_device_list[iter],path,  errno));			   
               STORAGE_FREE(pXStoreDeviceInfo->device.name);
               pXStoreDeviceInfo->device.name  = NULL;   
               STORAGE_FREE(pXStoreDeviceInfo);
               pXStoreDeviceInfo  = NULL;   
               STORAGE_FREE(linkpath);			   
               close(fd);
               iter++;
               continue; 
               /*DBUG_RETURN(-1);*/
            }
            STORAGE_FREE(linkpath);			
         }
#else
         {
            struct stat stat_buf;

            ret = stat(mass_storage_device_list[iter], &stat_buf);
            if (ret < 0)
            {
               DBUG_PRINT("storage_devices_management_init", ("stat() failed, errno = %d", errno));

               STORAGE_FREE( pXStoreDeviceInfo->device.name );
               pXStoreDeviceInfo->device.name = NULL;   
               STORAGE_FREE( pXStoreDeviceInfo  );
               pXStoreDeviceInfo  = NULL;   
               close(fd);
               iter++;
               continue;
            }

            if (STORAGE_IDE_DISK_MAJOR(STORAGE_MAJOR(stat_buf.st_rdev)))
            {
               pXStoreDeviceInfo->deviceType = XSTORE_STORAGE_TYPE_MASS_STORAGE;

               pXStoreDeviceInfo->features = XSTORE_DEVICE_FEATURE_ATA_PASSTHROUGH
                  | XSTORE_DEVICE_FEATURE_POWER_IDLE 
                  | XSTORE_DEVICE_FEATURE_POWER_SLEEP
                  | XSTORE_DEVICE_FEATURE_POWER_STANDBY;                   
            }
            else if (STORAGE_SCSI_DISK_MAJOR(STORAGE_MAJOR(stat_buf.st_rdev)))
            {
               pXStoreDeviceInfo->deviceType = XSTORE_STORAGE_TYPE_MASS_STORAGE;
               pXStoreDeviceInfo->features = XSTORE_DEVICE_FEATURE_REMOVABLE;
            }
            else
            {
               /*do nothing*/
            }
         }
#endif 
         /* power state */
         /* by default XSTORE_POWER_NORMAL, power management is not yet implemented */
         pXStoreDeviceInfo->powerState = XSTORE_POWER_NORMAL;

#if defined (_STORAGE_LINUX_STB) || defined (_STORAGE_WIN32)
         {
            uint32_t uBlkSectorSize=0;
            __storage_uint64_t uBlkSectorCount;

            /* Get the sector size of device */
            ret = ioctl(fd, BLKSSZGET, &uBlkSectorSize);
            if (ret < 0)
            {
               pXStoreDeviceInfo->sectorSize = 0;
               DBUG_PRINT("storage_insert_mass_storage_deviceinfo", ("BLKSSZGET failed\n"));
            }
            else
            {
               pXStoreDeviceInfo->sectorSize = uBlkSectorSize;
            }

            /* Get the sector count */
            ret = do_blkgetsize(fd, uBlkSectorSize, &uBlkSectorCount);
            if (ret < 0)
            {
               pXStoreDeviceInfo->sectorCount=0;
               DBUG_PRINT("storage_insert_mass_storage_deviceinfo", ("do_blkgetsize() failed\n"));
            }
            else
            {
               pXStoreDeviceInfo->sectorCount = storage_ull2ll_compliant(uBlkSectorCount);
            }
         }
#endif
         /*Add the Mass Storage Device into the Global device list.*/
         myListXStoreDeviceInfo = listXStoreDeviceInfo_insert_end(myListXStoreDeviceInfo, pXStoreDeviceInfo);
         if(!myListXStoreDeviceInfo ){
            DBUG_PRINT("storage_insert_mass_storage_deviceinfo", ("listXStoreDeviceInfo_insert_end failed(returned NULL)\n"));
            STORAGE_FREE( pXStoreDeviceInfo->device.name );
            pXStoreDeviceInfo->device.name = NULL;   
            STORAGE_FREE( pXStoreDeviceInfo  );
            pXStoreDeviceInfo  = NULL;            
            close(fd);
            set_errno(ENOMEM);
            DBUG_RETURN(-1);
         }
         close(fd);

         /*Get the partition info for this device and add this into the Global device list*/
         ret = storage_partitions_management_update(pXStoreDeviceInfo);
         if (ret < 0)
         {
            DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
                  ("storage_partitions_management_update() failed errno = %d", errno));
            if(get_errno() == ENOMEM)
            {
                DBUG_RETURN(-1);            
            }
         }
      }
      else
      {
         DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
               ("Could not open the device (%s). Possibly the device is not present (errno = %d).", \
               mass_storage_device_list[iter], errno));         
      }
      iter++;
   }
   DBUG_RETURN(0);
}

/**
 ******************************************************************
 * @brief Device and Partition info for all Mass storage devices are
 * removed from the list.
 *
 * @param list - Gloabl device list
 *
 * @return 0/-1 on success/fail
 *
 ******************************************************************* 
 */
static listXStoreDeviceInfo * storage_remove_mass_storage_deviceinfo(listXStoreDeviceInfo * list)
{
   listXStoreDeviceInfo * listMove;
   listXStoreDeviceInfo * listMovePrev;
   listXStoreDeviceInfo * listHeadNode;
   uint32_t iter;

   DBUG_ENTER("storage_remove_mass_storage_deviceinfo");
   listMovePrev = NULL;
   listHeadNode = list;
   listMove = list ; 

   while  (listMove != NULL )
   {
      if (listMove->deviceElem ->deviceType == XSTORE_STORAGE_TYPE_MASS_STORAGE) 
      {
         if (listMovePrev == NULL)
         {
            listHeadNode = listMove->devNext;
         }  
         else
         {
            listMovePrev->devNext = listMove->devNext;
         }  
         STORAGE_FREE(listMove->deviceElem->device.name);

         for (iter = 3U; iter < MAX_PARTITIONS ; iter++)
         {
            if (listMove->storageDiskInfoPerDevice->diskBuffer[iter] != NULL)
            {
               STORAGE_FREE(listMove->storageDiskInfoPerDevice->diskBuffer[iter]);
            }
         }
         STORAGE_FREE(listMove->storageDiskInfoPerDevice);

         STORAGE_FREE(listMove->deviceElem);
         STORAGE_FREE(listMove);

         if (listMovePrev == NULL)
         {
            listMove = listHeadNode;
         }  
         else
         {
            listMove = listMovePrev->devNext;
         }  
      }
      else
      {
         listMovePrev = listMove;
         listMove = listMove->devNext;
      }
   }
   DBUG_RETURN(listHeadNode);
}  

#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
/**
 ******************************************************************
 * @brief Device and Partition info for all SD and MMC storage devices are
 * added into the list.
 *
 *
 * @param list - Gloabl device list
 *
 * @return 0/-1 on success/fail
 *
 ******************************************************************* 
 */ 
static int32_t storage_insert_sd_mmc_storage_deviceinfo(listXStoreDeviceInfo * list)
{
    int         fd;   
    int         ret = -1;
    int         iter;
    XStoreDeviceInfo * pXStoreDeviceInfo = NULL;
    char        non_mbr_device = 0;
    DBUG_ENTER("storage_insert_sd_mmc_storage_deviceinfo");

    iter = 0;

    while(sd_mmc_storage_device_list[iter] != NULL) 
    {
#ifdef _STORAGE_NON_MBR_MMC_DEVICE_NAME
        {
            uint8_t indx = 0;
            while(non_mbr_storage_device_list[indx])
            {
                if(!strcmp(non_mbr_storage_device_list[indx],sd_mmc_storage_device_list[iter]))
                {
                    if(strlen(non_mbr_storage_device_list[indx]) == strlen(sd_mmc_storage_device_list[iter]))
                    {
                        DBUG_PRINT("mmc_storage_device_list",("Ignore to enumerate non_mbr storage device[%d] name[%s]",
                                indx, non_mbr_storage_device_list[indx]));
                        non_mbr_device = 1;
                        break;
                    }
                }

                indx++;
            }
        }
#endif /* _STORAGE_NON_MBR_MMC_DEVICE_NAME */

        if(0 == non_mbr_device)
        {
            /* Open SD/MMC Storage Device with RDWR mode */
            fd = open(sd_mmc_storage_device_list[iter], O_RDWR);
            if(fd >= 0) 
            {
                /* SD/MMC storage device is available */
                DBUG_PRINT("storage_insert_sd_mmc_storage_deviceinfo", \
                ("SD/MMC storage device [%s] is available",  sd_mmc_storage_device_list[iter] ));

                pXStoreDeviceInfo = (XStoreDeviceInfo *)STORAGE_MALLOC(sizeof(XStoreDeviceInfo));
                if(pXStoreDeviceInfo == NULL)
                {
                    DBUG_PRINT("storage_insert_sd_mmc_storage_deviceinfo", ("malloc() failed, errno = %d", errno));
                    set_errno(ENOMEM);
                    close(fd);      
                    DBUG_RETURN(-1);
                }
                DBUG_PRINT_MEM("storage_insert_sd_mmc_storage_deviceinfo", pXStoreDeviceInfo);

                /* Add Device info */
                memset(pXStoreDeviceInfo, 0, sizeof(XStoreDeviceInfo));
                pXStoreDeviceInfo->device.name = (char *)STORAGE_MALLOC(strlen(sd_mmc_storage_device_list[iter]) + 1U);
                if(pXStoreDeviceInfo->device.name == NULL)
                {
                    DBUG_PRINT("storage_insert_sd_mmc_storage_deviceinfo", ("malloc() failed, errno = %d", errno));
                    STORAGE_FREE(pXStoreDeviceInfo);
                    pXStoreDeviceInfo  = NULL;   
                    set_errno(ENOMEM);
                    close(fd);
                    DBUG_RETURN(-1);
                }
                DBUG_PRINT_MEM("storage_insert_sd_mmc_storage_deviceinfo", pXStoreDeviceInfo->device.name);

                /* Add device name */
                memset(pXStoreDeviceInfo->device.name, 0, strlen(sd_mmc_storage_device_list[iter]) + 1U);
                memcpy(pXStoreDeviceInfo->device.name,sd_mmc_storage_device_list[iter],strlen(sd_mmc_storage_device_list[iter]));
                pXStoreDeviceInfo->device.length = strlen(sd_mmc_storage_device_list[iter]) + 1U;

#if defined(_STORAGE_LINUX)
                {
                    char     path[STORAGE_MAX_PATH_SIZE]={0};
                    char     *linkpath = NULL; 			
                    char     pathname[STORAGE_MAX_PATH_SIZE]={0}; 	 
                    uint32_t uBlkSectorSize=0;
                    __storage_uint64_t uBlkSectorCount;

                    pXStoreDeviceInfo->deviceType = XSTORE_STORAGE_TYPE_FLASH;

                    linkpath = (char *)STORAGE_MALLOC(STORAGE_ABSOLUTE_PATH_SIZE);
                    if(linkpath == NULL)
                    {
                        DBUG_PRINT("storage_insert_sd_mmc_storage_deviceinfo", ("malloc() failed, errno = %d", errno));
                        STORAGE_FREE(pXStoreDeviceInfo->device.name);
                        pXStoreDeviceInfo->device.name  = NULL;   
                        STORAGE_FREE(pXStoreDeviceInfo);
                        pXStoreDeviceInfo  = NULL;   
                        close(fd);
                        set_errno(ENOMEM);
                        DBUG_RETURN(-1);
                    }		 
                    DBUG_PRINT_MEM("storage_insert_sd_mmc_storage_deviceinfo", linkpath)

                    memset(linkpath, 0, STORAGE_ABSOLUTE_PATH_SIZE);

                    /*If a device is physically present,It will have an entry in sys file system.*/
                    storage_get_name_from_path ( sd_mmc_storage_device_list[iter], pathname, STORAGE_MAX_PATH_SIZE);

                    storagestrcpy(path,"/sys/block/");
                    storagestrcat(path,pathname);
                    storagestrcat(path,"/device");

                    /*Get the abolute path of the device for sysfs entry*/
                    if(NULL != realpath(path, linkpath))		 
                    {
                        DBUG_PRINT("storage_insert_sd_mmc_storage_deviceinfo", \
                        ("Absolute path of the device found.  device:[%s]  sysfs path:[%s] Absolute path:[%s]", \
                        sd_mmc_storage_device_list[iter],path, linkpath));
#if !defined(_STORAGE_eMMC_DEVICE_SUPPORTED)
                    pXStoreDeviceInfo->features = XSTORE_DEVICE_FEATURE_REMOVABLE;
#endif /* !_STORAGE_eMMC_DEVICE_SUPPORTED */
                    }
                    else
                    {
                        /*If no sysfs entry for the device is found, ignore this device and
                        continue with the next device.*/                
                        DBUG_PRINT("storage_insert_sd_mmc_storage_deviceinfo", \
                        ("realpath failed for device: [%s] sysfs path :[%s] , errno = %d", \
                        sd_mmc_storage_device_list[iter],path,  errno));			   
                        STORAGE_FREE(pXStoreDeviceInfo->device.name);
                        pXStoreDeviceInfo->device.name  = NULL;   
                        STORAGE_FREE(pXStoreDeviceInfo);
                        pXStoreDeviceInfo  = NULL;   
                        STORAGE_FREE(linkpath);			   
                        close(fd);
                        iter++;
                        continue; 
                        /*DBUG_RETURN(-1);*/
                    }
                    STORAGE_FREE(linkpath);			

                    /* Set power state by default XSTORE_POWER_NORMAL */
                    pXStoreDeviceInfo->powerState = XSTORE_POWER_NORMAL;

                    /* Get the sector size of device */
                    ret = ioctl(fd, BLKSSZGET, &uBlkSectorSize);
                    if (ret < 0)
                    {
                        pXStoreDeviceInfo->sectorSize = 0;
                        DBUG_PRINT("storage_insert_sd_mmc_storage_deviceinfo", ("BLKSSZGET failed"));
                    }
                    else
                    {
                        pXStoreDeviceInfo->sectorSize = uBlkSectorSize;
                        DBUG_PRINT("storage_insert_sd_mmc_storage_deviceinfo", ("sectorSize[%u]",pXStoreDeviceInfo->sectorSize));
                    }

                    /* Get the sector count */
                    ret = do_blkgetsize(fd, uBlkSectorSize, &uBlkSectorCount);
                    if (ret < 0)
                    {
                        pXStoreDeviceInfo->sectorCount=0;
                        DBUG_PRINT("storage_insert_sd_mmc_storage_deviceinfo", ("do_blkgetsize() failed"));
                    }
                    else
                    {
                        pXStoreDeviceInfo->sectorCount = storage_ull2ll_compliant(uBlkSectorCount);
                        DBUG_PRINT("storage_insert_sd_mmc_storage_deviceinfo", ("SectorCount[%llu]",pXStoreDeviceInfo->sectorCount));
                    }
                }
#endif
                /* Add MMC Device into the Global device list */
                myListXStoreDeviceInfo = listXStoreDeviceInfo_insert_end(myListXStoreDeviceInfo, pXStoreDeviceInfo);
                if(!myListXStoreDeviceInfo )
                {
                    DBUG_PRINT("storage_insert_sd_mmc_storage_deviceinfo", ("listXStoreDeviceInfo_insert_end failed(returned NULL)\n"));
                    STORAGE_FREE( pXStoreDeviceInfo->device.name );
                    pXStoreDeviceInfo->device.name = NULL;   
                    STORAGE_FREE( pXStoreDeviceInfo  );
                    pXStoreDeviceInfo  = NULL;            
                    close(fd);
                    set_errno(ENOMEM);
                    DBUG_RETURN(-1);
                }
                close(fd);

                /*Get the partition info for this device and add this into the Global device list*/
                ret = storage_partitions_management_update(pXStoreDeviceInfo);
                if (ret < 0)
                {
                    DBUG_PRINT("storage_insert_sd_mmc_storage_deviceinfo", \
                    ("storage_partitions_management_update() failed errno = %d", errno));
                    if(get_errno() == ENOMEM)
                    {
                        DBUG_RETURN(-1);            
                    }
                }
            }
            else
            {
                DBUG_PRINT("storage_insert_sd_mmc_storage_deviceinfo", \
                       ("Could not open the device (%s) (errno = %d)", \
                       sd_mmc_storage_device_list[iter], errno));         
            }
        }
        iter++;
    }
    DBUG_RETURN(0);
}

/**
 ******************************************************************
 * @brief Device and Partition info for all SD/MMC storage devices are
 * removed from the list.
 *
 * @param list - Gloabl device list
 *
 * @return 0/-1 on success/fail
 *
 ******************************************************************* 
 */
static listXStoreDeviceInfo * storage_remove_sd_mmc_storage_deviceinfo(listXStoreDeviceInfo * list)
{
    listXStoreDeviceInfo * listMove;
    listXStoreDeviceInfo * listMovePrev;
    listXStoreDeviceInfo * listHeadNode;
    uint32_t iter;

    DBUG_ENTER("storage_remove_sd_mmc_storage_deviceinfo");
    listMovePrev = NULL;
    listHeadNode = list;
    listMove = list ; 

    while(listMove != NULL)
    {
        if((strstr(listMove->deviceElem->device.name, "/dev/mmc")) \
            && (listMove->deviceElem->deviceType == XSTORE_STORAGE_TYPE_FLASH) \
            && ((listMove->deviceElem->features & XSTORE_DEVICE_NOT_PARTITIONABLE) != XSTORE_DEVICE_NOT_PARTITIONABLE)
#if !defined(_STORAGE_eMMC_DEVICE_SUPPORTED)
            && (listMove->deviceElem->features & XSTORE_DEVICE_FEATURE_REMOVABLE)
#endif /* _STORAGE_eMMC_DEVICE_SUPPORTED */
            )
        {
            if(listMovePrev == NULL)
            {
                listHeadNode = listMove->devNext;
            }  
            else
            {
                listMovePrev->devNext = listMove->devNext;
            }
            DBUG_PRINT("storage_remove_sd_mmc_storage_deviceinfo",
                        ("dev[%s] Type[%X] -> Removed",
                        (listMove->deviceElem ? listMove->deviceElem->device.name :""),
                        (listMove->deviceElem ? listMove->deviceElem->deviceType : 0)));

            /* Device and Partition info for all SD/MMC storage devices are removed from the list */
            STORAGE_FREE(listMove->deviceElem->device.name);
            if(listMove->storageDiskInfoPerDevice != NULL)
            {
                for(iter = 3U; iter < MAX_PARTITIONS ; iter++)
                {
                    if(listMove->storageDiskInfoPerDevice->diskBuffer[iter] != NULL)
                    {
                        STORAGE_FREE(listMove->storageDiskInfoPerDevice->diskBuffer[iter]);
                    }
                }
            }
            STORAGE_FREE(listMove->storageDiskInfoPerDevice);
            STORAGE_FREE(listMove->deviceElem);
            STORAGE_FREE(listMove);

            if (listMovePrev == NULL)
            {
                listMove = listHeadNode;
            }  
            else
            {
                listMove = listMovePrev->devNext;
            }  
        }
        else
        {
            DBUG_PRINT("storage_remove_sd_mmc_storage_deviceinfo",
                        ("dev[%s] Type[%X]",
                        (listMove->deviceElem ? listMove->deviceElem->device.name :""),
                        (listMove->deviceElem ? listMove->deviceElem->deviceType : 0)));
            listMovePrev = listMove;
            listMove = listMove->devNext;
        }
    }
    DBUG_RETURN(listHeadNode);
}

#if defined(_STORAGE_NON_MBR_MMC_DEVICE_NAME) && defined(_STORAGE_NON_MBR_MMC_PARTITION_NAME)
/**
 ******************************************************************
 * @brief Enumeration of all the non-mbr storage partition as flash_device with 
 * only one partition and enumerated devices are added into the list.
 *
 *
 * @param list - Gloabl device list
 *
 * @return 0/-1 on success/fail
 *
 ******************************************************************* 
 */ 
static int32_t storage_enumerate_non_mbr_device_partition(listXStoreDeviceInfo * list)
{
    int         fd;   
    int         ret = -1;
    uint8_t     iter;
    XStoreDeviceInfo * pXStoreDeviceInfo = NULL;
    DBUG_ENTER("storage_enumerate_non_mbr_device_partition");

    iter = 0;

    while(non_mbr_storage_partition_list[iter] != NULL) 
    {
        /* Open SD/MMC Storage Device partition with RDWR mode */
        fd = open(non_mbr_storage_partition_list[iter], O_RDWR);
        if(fd >= 0) 
        {
            /* SD/MMC storage device partition is available */
            DBUG_PRINT("storage_enumerate_non_mbr_device_partition", \
            ("Non-MBR storage device[%s] is available",non_mbr_storage_partition_list[iter]));

            pXStoreDeviceInfo = (XStoreDeviceInfo *)STORAGE_MALLOC(sizeof(XStoreDeviceInfo));
            if(pXStoreDeviceInfo == NULL)
            {
                DBUG_PRINT("storage_enumerate_non_mbr_device_partition", ("malloc() failed, errno = %d", errno));
                set_errno(ENOMEM);
                close(fd);      
                DBUG_RETURN(-1);
            }
            DBUG_PRINT_MEM("storage_enumerate_non_mbr_device_partition", pXStoreDeviceInfo);

            /* Add Device info */
            memset(pXStoreDeviceInfo, 0, sizeof(XStoreDeviceInfo));
            pXStoreDeviceInfo->device.name = (char *)STORAGE_MALLOC(strlen(non_mbr_storage_partition_list[iter]) + 1U);
            if(pXStoreDeviceInfo->device.name == NULL)
            {
                DBUG_PRINT("storage_enumerate_non_mbr_device_partition", ("malloc() failed, errno = %d", errno));
                STORAGE_FREE(pXStoreDeviceInfo);
                pXStoreDeviceInfo  = NULL;   
                set_errno(ENOMEM);
                close(fd);
                DBUG_RETURN(-1);
            }
            DBUG_PRINT_MEM("storage_enumerate_non_mbr_device_partition", pXStoreDeviceInfo->device.name);

            /* Add device name */
            memset(pXStoreDeviceInfo->device.name, 0, strlen(non_mbr_storage_partition_list[iter]) + 1U);
            memcpy(pXStoreDeviceInfo->device.name,non_mbr_storage_partition_list[iter],strlen(non_mbr_storage_partition_list[iter]));
            pXStoreDeviceInfo->device.length = strlen(non_mbr_storage_partition_list[iter]) + 1U;

#if defined(_STORAGE_LINUX)
            {
                char     path[STORAGE_MAX_PATH_SIZE]={0};
                char     *linkpath = NULL; 			
                char     pathname[STORAGE_MAX_PATH_SIZE]={0},
                         devicename[NDS_MAX_DEV_LENGTH]={0}; 	 
                uint32_t uBlkSectorSize=0;
                __storage_uint64_t uBlkSectorCount;

                pXStoreDeviceInfo->deviceType = XSTORE_STORAGE_TYPE_FLASH;

                linkpath = (char *)STORAGE_MALLOC(STORAGE_ABSOLUTE_PATH_SIZE);
                if(linkpath == NULL)
                {
                    DBUG_PRINT("storage_enumerate_non_mbr_device_partition", ("malloc() failed, errno = %d", errno));
                    STORAGE_FREE(pXStoreDeviceInfo->device.name);
                    pXStoreDeviceInfo->device.name  = NULL;   
                    STORAGE_FREE(pXStoreDeviceInfo);
                    pXStoreDeviceInfo  = NULL;   
                    close(fd);
                    set_errno(ENOMEM);
                    DBUG_RETURN(-1);
                }		 
                DBUG_PRINT_MEM("storage_enumerate_non_mbr_device_partition", linkpath)

                memset(linkpath, 0, STORAGE_ABSOLUTE_PATH_SIZE);

                /*If a device is physically present,It will have an entry in sys file system.*/
                storage_get_name_from_path(non_mbr_storage_partition_list[iter], pathname, STORAGE_MAX_PATH_SIZE);

                storagestrcpy(path,"/sys/block/");

                /* Extrating device name for given partition name */
                storage_get_mmc_dev_name_from_partition_name(non_mbr_storage_partition_list[iter],devicename);
                storagestrcat(path,devicename);
                storagestrcat(path,"/");

                storagestrcat(path,pathname);
                storagestrcat(path,"/partition");

                /*Get the abolute path of the device for sysfs entry*/
                if(NULL != realpath(path, linkpath))		 
                {
                    DBUG_PRINT("storage_enumerate_non_mbr_device_partition", \
                    ("Absolute path of the device found.  device:[%s]  sysfs path:[%s] Absolute path:[%s]", \
                    non_mbr_storage_partition_list[iter],path, linkpath));
#if !defined(_STORAGE_eMMC_DEVICE_SUPPORTED)
                    pXStoreDeviceInfo->features = XSTORE_DEVICE_FEATURE_REMOVABLE;
#endif /* !_STORAGE_eMMC_DEVICE_SUPPORTED */
                    pXStoreDeviceInfo->features |= XSTORE_DEVICE_FEATURE_NOT_PARTITIONABLE;
                }
                else
                {
                    /*If no sysfs entry for the device is found, ignore this device and
                    continue with the next device.*/                
                    DBUG_PRINT("storage_enumerate_non_mbr_device_partition", \
                    ("realpath failed for device: [%s] sysfs path :[%s] , errno = %d", \
                    non_mbr_storage_partition_list[iter],path,  errno));			   
                    STORAGE_FREE(pXStoreDeviceInfo->device.name);
                    pXStoreDeviceInfo->device.name  = NULL;   
                    STORAGE_FREE(pXStoreDeviceInfo);
                    pXStoreDeviceInfo  = NULL;   
                    STORAGE_FREE(linkpath);			   
                    close(fd);
                    iter+=2;
                    continue; 
                    /*DBUG_RETURN(-1);*/
                }
                STORAGE_FREE(linkpath);			

                /* Set power state by default XSTORE_POWER_NORMAL */
                pXStoreDeviceInfo->powerState = XSTORE_POWER_NORMAL;

                /* Get the sector size of device */
                ret = ioctl(fd, BLKSSZGET, &uBlkSectorSize);
                if (ret < 0)
                {
                    pXStoreDeviceInfo->sectorSize = 0;
                    DBUG_PRINT("storage_enumerate_non_mbr_device_partition", ("BLKSSZGET failed"));
                }
                else
                {
                    pXStoreDeviceInfo->sectorSize = uBlkSectorSize;
                    DBUG_PRINT("storage_enumerate_non_mbr_device_partition", ("sectorSize[%u]",pXStoreDeviceInfo->sectorSize));
                }

                /* Get the sector count */
                ret = do_blkgetsize(fd, uBlkSectorSize, &uBlkSectorCount);
                if (ret < 0)
                {
                    pXStoreDeviceInfo->sectorCount=0;
                    DBUG_PRINT("storage_enumerate_non_mbr_device_partition", ("do_blkgetsize() failed"));
                }
                else
                {
                    pXStoreDeviceInfo->sectorCount = storage_ull2ll_compliant(uBlkSectorCount);
                    DBUG_PRINT("storage_enumerate_non_mbr_device_partition", ("SectorCount[%llu]",pXStoreDeviceInfo->sectorCount));
                }
            }
#endif
            /* Add MMC Device into the Global device list */
            myListXStoreDeviceInfo = listXStoreDeviceInfo_insert_end(myListXStoreDeviceInfo, pXStoreDeviceInfo);
            if(!myListXStoreDeviceInfo )
            {
                DBUG_PRINT("storage_enumerate_non_mbr_device_partition", ("listXStoreDeviceInfo_insert_end failed(returned NULL)\n"));
                STORAGE_FREE( pXStoreDeviceInfo->device.name );
                pXStoreDeviceInfo->device.name = NULL;   
                STORAGE_FREE( pXStoreDeviceInfo  );
                pXStoreDeviceInfo  = NULL;            
                close(fd);
                set_errno(ENOMEM);
                DBUG_RETURN(-1);
            }
            close(fd);

            /*Get the partition info for this device and add this into the Global device list*/
            ret = storage_partitions_management_update(pXStoreDeviceInfo);
            if (ret < 0)
            {
                DBUG_PRINT("storage_enumerate_non_mbr_device_partition", \
                ("storage_partitions_management_update() failed errno = %d", errno));
                if(get_errno() == ENOMEM)
                {
                    DBUG_RETURN(-1);            
                }
            }
        }
        else
        {
            DBUG_PRINT("storage_enumerate_non_mbr_device_partition", \
                   ("Could not open the device (%s) (errno = %d)", \
                   non_mbr_storage_partition_list[iter], errno));         
        }
        iter+=2;
    }
    DBUG_RETURN(0);
}

/**
 ******************************************************************
 * @brief storage non_mbr partition info details are updated 
 *
 * @param list - Non-MBR Partition Info
 *
 * @return 0/-1 on success/fail
 *
 ******************************************************************* 
 */ 
int32_t storage_non_mbr_partition_info_update(XStorePartitionInfo * pXStorePartitionInfo)
{
    int         ret = -1;
    uint8_t     iter, indx;
    DBUG_ENTER("storage_non_mbr_partition_info_update");

    iter = 0;
    while(non_mbr_storage_partition_list[iter] != NULL) 
    {
        if(!strncmp(non_mbr_storage_partition_list[iter],pXStorePartitionInfo->device.name,NDS_MAX_DEV_LENGTH))
        {
            if(strlen(non_mbr_storage_partition_list[iter]) == strlen(pXStorePartitionInfo->device.name))
            {
                /* ToDo: need to define macro for mmc devMMC block partitiom name allocated like this mmcblk0pX or mmcblock0pX */
                if(!strstr(non_mbr_storage_partition_list[iter+1],"/dev/"))
                {
                    for(indx=0; indx < (sizeof(partition_type_list)/sizeof(storage_partition_name_t)); indx++)
                    {
                        if(!strcasecmp(non_mbr_storage_partition_list[iter+1],partition_type_list[indx].name))
                        {
                            DBUG_PRINT("storage_non_mbr_partition_info_update", \
                                   ("Helper Config Non-MBR partition set%d [%s,%s]",iter,non_mbr_storage_partition_list[iter],
                                   non_mbr_storage_partition_list[iter+1]));

                            pXStorePartitionInfo->type=partition_type_list[indx].type;

                            switch(pXStorePartitionInfo->type)
                            {
                                case XSTORE_FS_EXT_GENERIC:
                                {
                                    pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_CHECKABLE;
                                    pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_ALT_SUPERBLOCK;			

                                    ret = storage_get_extfs_type(non_mbr_storage_partition_list[iter]);
                                    if(ret == STORAGE_FS_EXT4)
                                    {
                                        DBUG_PRINT("storage_non_mbr_partition_info_update", \
                                            ("Partition[%s] config_extfs_type[%s] ext_sb_type[STORAGE_FS_EXT4]",
                                            non_mbr_storage_partition_list[iter],non_mbr_storage_partition_list[iter+1]));            
                                        pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_EXT4;                        
                                    }
                                    else if(ret == STORAGE_FS_EXT3)
                                    {
                                        DBUG_PRINT("storage_non_mbr_partition_info_update", \
                                            ("Partition[%s] config_extfs_type[%s] ext_sb_type[STORAGE_FS_EXT3]",
                                            non_mbr_storage_partition_list[iter],non_mbr_storage_partition_list[iter+1]));            
                                        pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_EXT3;                        
                                    }
                                    else if(ret == STORAGE_FS_EXT2)
                                    {
                                        DBUG_PRINT("storage_non_mbr_partition_info_update", \
                                            ("Partition[%s] config_extfs_type[%s] ext_sb_type[STORAGE_FS_EXT2]",
                                            non_mbr_storage_partition_list[iter],non_mbr_storage_partition_list[iter+1]));                                 
                                    }            
                                    else if(ret == STORAGE_FS_NON_EXT)
                                    {
                                        DBUG_PRINT("storage_non_mbr_partition_info_update", \
                                            ("Partition[%s] config_extfs_type[%s] ext_sb_type[STORAGE_FS_NON_EXT]",
                                            non_mbr_storage_partition_list[iter],non_mbr_storage_partition_list[iter+1]));            
                                    
/* 
 * Commented the below EXT2 format fix as per PDM suggestion as part of WP3290
 * This means that client attempts to mount will fail (due to the corrupt superblock), 
 * and PDM will be able to decide itself whether to try recovery operations or re-format the partition.
 */
 #if 0
                                        ret = storage_format_with_ext2(non_mbr_storage_partition_list[iter]);
                                        {
                                            if(ret == 0)
                                            {
                                                DBUG_PRINT("storage_non_mbr_partition_info_update", \
                                                    ("storage_format_with_ext2 successfully formated the partition with ext2 \n"  \
                                                    "Returning EXT2 as partition type."));                    
                                            }
                                            else
                                            {
                                                DBUG_PRINT("ERROR: storage_non_mbr_partition_info_update", \
                                                    ("ERROR: storage_format_with_ext2 failed.")); 
                                                DBUG_RETURN(-1);
                                            }
                                        }
#endif /* #if 0 */
                                    }
                                    else
                                    {
                                        DBUG_PRINT("ERROR: storage_non_mbr_partition_info_update", \
                                            ("ERROR: storage_get_extfs_type failed.")); 
                                        DBUG_RETURN(-1);
                                    }
                                }
                                    break;

                                default:
                                {
                                    DBUG_PRINT("ERROR: storage_non_mbr_partition_info_update", \
                                            ("ERROR: invalid/un-supported type[0x%X]",pXStorePartitionInfo->type)); 
                                    DBUG_RETURN(-1);
                                }
                            }
                            break;
                        }
                    }
                 
                }
                else
                {
                    DBUG_PRINT("storage_non_mbr_partition_info_update", \
                       ("Partition[%s,%s] FSType not mentioned!! Define " "partition name"",type" " [Ex:""/dev/mmcblk0p1"",""EXT3""]",
                       non_mbr_storage_partition_list[iter],non_mbr_storage_partition_list[iter+1]));
                }
                break;
            }
        }

        /* Increment index by 2, becoz partition configured in the format of {"/dev/mmcblk0p1","EXT3"} in heleprs_config.mk */
        iter+=2;
    }

    DBUG_RETURN(0);
}
#endif /* _STORAGE_NON_MBR_MMC_DEVICE_NAME && _STORAGE_NON_MBR_MMC_PARTITION_NAME */
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */
#endif

#if defined(_STORAGE_LINUX)
/**
 **********************************************************************
 *
 * @brief This function will return device name from the device path.
 * For Example: If path = /dev/hda, this API will return hda.
 *
 * @param[in] path, len
 * @param[out] name - device name
 * 
 * @return -1/0 on fail/success
 *
 **********************************************************************
 */
static int storage_get_name_from_path(const char *path, char *name, size_t len)
{
   char tmp[STORAGE_MAX_PATH_SIZE];
   char *n = NULL;

   DBUG_ENTER("storage_get_name_from_path");

   if (!path || !name || len == 0) {
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }
   memset(tmp, 0, STORAGE_MAX_PATH_SIZE);
   storagestrcpy(tmp, path);
   n = strrchr(tmp, '/');
   if (n == NULL) {
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }
   if (*(n+1) == '\0') {
      *n = '\0';
      n = strrchr(tmp, '/');
      if (n == NULL) {
         set_errno(EINVAL);
         DBUG_RETURN(-1);
      }
   }
   n++;
   storagestrcpymax((name), (n), (len));
   DBUG_RETURN(0);
}

#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
/**
 ******************************************************************
 * @brief Get mmc device name from MMC partition partiton name. 
 * For example, /dev/mmcblk0 (or)/dev/mmcblock0 will be retreived from /dev/mmcblk0p1 (or)/dev/mmcblock0p1
 * @input[in]   name - (MMC partition name)
 * @input[out]  pMmcDevname - (Pointer to store MMC Device name)
 * @return 0/-1 on success/fail
 *******************************************************************
 */
static int32_t storage_get_mmc_dev_name_from_partition_name(const char *name,char *pMmcDevname)
{
	int ret = -1;
    char *devNameStart = NULL,
         *partitionNumStr;
    
    /* Validating MMC block partition name format /dev/mmcblkXpY (or) /dev/mmcblockXpY */
    if(name[0] == '/')
    {
        /* Locating /mmcblkXpY (or) /mmcblockXpY*/
        devNameStart = strstr((name + 1),"/");
        if(NULL != devNameStart)
        {
            /* Trancating '/' string format */
            devNameStart +=1;
            /* 
             * Locating "p" to find-out partition number, because all the MMC block 
             * partition format /dev/mmcblkXpY: X- Device instance and Y- Patition Instance
             */
            partitionNumStr = strstr(devNameStart,"p");
            if(partitionNumStr != NULL)
            {
                strncpy(pMmcDevname,devNameStart,(strlen(devNameStart)-strlen(partitionNumStr)));
                DBUG_PRINT("xstore_get_partition_info", ("Extracted Device[%s] from Partition[%s]",pMmcDevname,name));
                ret = 0;                
            }
            else
            {
                DBUG_PRINT("xstore_get_partition_info",\
                    ("ERROR: Invalid Input Partition Name[%s]!! it should be /dev/mmcblkXpY!",name));
            }
        }
    }
    
	return ret;
}
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */
#endif 

