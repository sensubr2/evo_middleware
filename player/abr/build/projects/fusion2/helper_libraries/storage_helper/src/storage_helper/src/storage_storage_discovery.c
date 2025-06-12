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

/* private include */
#include <storage_priv.h>
#if defined (_STORAGE_WIN32)
#include <private/stbsharddisk.h>
#include <storage_LongLong.h>
#endif


#if !defined(_STORAGE_BSD)
/**
 * @brief Customised macro to copy max number of bytes from src to dest buffer
 */
#define storagestrcpymax(to, from, max) \
   do { \
      to[max-1] = '\0'; \
      strncpy(to, from, max-1); \
   } while (0)

/**
 * @brief Customised macro to concatenate two strings
 */
#define storagestrcatmax(to, from, max) \
   do { \
      to[max-1] = '\0'; \
      strncat(to, from, max - strlen(to)-1); \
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

#define storagestrcpy(to, from)  strncpy(to, from, sizeof(to)-1) /**< @brief Macro for  strncpy.*/
#define storagestrcat(to, from)  strncat(to, from, sizeof(to) - strlen(to)-1) /**< @brief Macro for  strncat.*/

/*static functions*/
static listXStoreDeviceInfo * storage_remove_mass_storage_deviceinfo(listXStoreDeviceInfo * list);
static int32_t storage_insert_mass_storage_deviceinfo(listXStoreDeviceInfo * list);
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
   "/dev/nds/nvram0",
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
#if defined(_STORAGE_FLASH_NAME) 
   _STORAGE_FLASH_NAME,
#endif 
#if defined (_STORAGE_SECONDARY_FLASH_NAME)
  _STORAGE_SECONDARY_FLASH_NAME,
#endif
#endif 
   "/dev/nds/nvram0",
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
            errno = ENOMEM;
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
            errno = ENOMEM;
            DBUG_RETURN(-1);
         }
         DBUG_PRINT_MEM("storage_devices_management_init", pXStoreDeviceInfo->device.name);
         memset(pXStoreDeviceInfo->device.name, 0, strlen(devices_list[iter]) + 1U);
         sprintf(pXStoreDeviceInfo->device.name, devices_list[iter]);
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
         if ( (0 == strncmp(devices_list[iter], "/dev/nds/flash0", strlen("/dev/nds/flash0")))
#if defined (_STORAGE_LINUX_FLASH)              
#if defined (_STORAGE_FLASH_NAME) 
               ||(0 == strncmp(devices_list[iter], _STORAGE_FLASH_NAME, strlen(_STORAGE_FLASH_NAME))) 
#endif
#if defined (_STORAGE_SECONDARY_FLASH_NAME) 
               ||(0 == strncmp(devices_list[iter], _STORAGE_SECONDARY_FLASH_NAME, strlen(_STORAGE_SECONDARY_FLASH_NAME))) 
#else
               ||(0 == strncmp(devices_list[iter], DEV_MTD_BLOCK, strlen(DEV_MTD_BLOCK))) 	       
#endif               
#endif
            )   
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
         else if (0 == strncmp(devices_list[iter], "/dev/nds/nvram0", strlen("/dev/nds/nvram0")))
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
            errno = ENOMEM;
            DBUG_RETURN(-1);
         }
         close(fd);

         /* Add Dummy partition information for this device into the list */
         ret = storage_partitions_management_update(pXStoreDeviceInfo);
         if (ret < 0)
         {
            DBUG_PRINT("storage_devices_management_init", 
                  ("storage_partitions_management_update() failed errno = %d", errno));
            if(errno == ENOMEM)
                DBUG_RETURN(-1);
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
      errno = EINVAL;
      DBUG_RETURN(-1);
   }
   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

#if !defined(_STORAGE_BSD)
   /*Remove all existing Mass storage devices from the list*/
   myListXStoreDeviceInfo = storage_remove_mass_storage_deviceinfo(myListXStoreDeviceInfo);

   /*Add all mass storage devices into the list*/
   ret = storage_insert_mass_storage_deviceinfo( myListXStoreDeviceInfo );
   if (ret < 0)
   {
      DBUG_PRINT("xstore_get_num_devices", ("Insert mass storage device info failed"));
      DBUG_RETURN(-1);
   }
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
      errno = EINVAL;
      DBUG_RETURN(-1);
   }

   if ((deviceInfo == NULL) || (deviceInfo->device.name == NULL))
   {
      DBUG_PRINT("xstore_get_device_info_by_num", ("memory for deviceInfo is not allocated"));
      /*Added errno for WP212*/
      errno = EINVAL;
      DBUG_RETURN(-1);
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   /*Search the list by index and retrieve the corresponding device info*/
   pXStoreDeviceInfo = listXStoreDeviceInfo_findElemByNum(myListXStoreDeviceInfo, deviceNumber);
   if (pXStoreDeviceInfo == NULL)
   {
      DBUG_PRINT("xstore_get_device_info_by_num", ("deviceNumber invalid"));
      errno = ENODEV;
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
      errno = EINVAL;
      DBUG_RETURN(-1);
   }

   if ((deviceInfo == NULL) || (deviceInfo->device.name == NULL))
   {
      DBUG_PRINT("xstore_get_device_info_by_name", ("memory for deviceInfo is not allocated"));
      /*Added errno for WP212*/
      errno = EINVAL;
      DBUG_RETURN(-1);
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   /*Search the list by device name and retrieve the corresponding device info*/
   pXStoreDeviceInfo = listXStoreDeviceInfo_findElemByName(myListXStoreDeviceInfo, device);
   if (pXStoreDeviceInfo == NULL)
   {
      DBUG_PRINT("xstore_get_device_info_by_name", ("no such device"));
      errno = ENODEV;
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
      errno = EINVAL;
      DBUG_RETURN(-1);
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   /* Get device info from the list, specified by a device name*/
   pXStoreDeviceInfo = listXStoreDeviceInfo_findElemByName(myListXStoreDeviceInfo, device);
   if (pXStoreDeviceInfo == NULL)
   {
      DBUG_PRINT("xstore_get_num_partitions", ("no such device"));
      errno = ENODEV;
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
   int32_t    ret = 0;
   XStoreDeviceInfo * pXStoreDeviceInfo = NULL;
   XStorePartitionInfo * pXStorePartitionInfo = NULL;

   DBUG_ENTER("xstore_get_partition_info");

   if (g_storageHelperApiInit != 1)
   {
      DBUG_PRINT("xstore_get_partition_info", ("Storage Helper API has not been initialised"));
      /*Added errno for WP212*/
      errno = EINVAL;
      DBUG_RETURN(-1);
   }

   if ((partitionInfo == NULL) || (partitionInfo->device.name == NULL))
   {
      DBUG_PRINT("xstore_get_partition_info", ("memory for partitionInfo is not allocated"));
      /*Added errno for WP212*/
      errno = EINVAL;
      DBUG_RETURN(-1);
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   /* Get device info from the list, specified by a device name*/
   pXStoreDeviceInfo = listXStoreDeviceInfo_findElemByName(myListXStoreDeviceInfo, device);
   if (pXStoreDeviceInfo == NULL)
   {
      DBUG_PRINT("xstore_get_partition_info", ("no such device"));
      errno = ENODEV;
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */


      DBUG_RETURN(-1);
   }

   pXStorePartitionInfo = listXStorePartitionInfo_findElemByNum(myListXStoreDeviceInfo, pXStoreDeviceInfo, partitionNumber);
   if (pXStorePartitionInfo == NULL)
   {
      DBUG_PRINT("xstore_get_partition_info", ("partitionNumber invalid"));
      errno = ENODEV;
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

/*we are currently not making decisions based on port number. (i.e., SATA_PORT_NUMBER is not used currently)*/
#ifdef _STORAGE_ESATA_DEVICES_SUPPORTED
#define SATA_PORT_NUMBER  ":0:0:0:0" 
#endif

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
int32_t storage_insert_mass_storage_deviceinfo(listXStoreDeviceInfo * list)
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
            errno=ENOMEM;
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
            errno=ENOMEM;
            close(fd);
            DBUG_RETURN(-1);
         }
         DBUG_PRINT_MEM("storage_insert_mass_storage_deviceinfo", pXStoreDeviceInfo->device.name);

         /*Add device name*/
         memset(pXStoreDeviceInfo->device.name, 0, strlen(mass_storage_device_list[iter]) + 1U);
         sprintf(pXStoreDeviceInfo->device.name, mass_storage_device_list[iter]);
         pXStoreDeviceInfo->device.length = strlen(mass_storage_device_list[iter]) + 1U;

#if  defined(_STORAGE_LINUX)
         {
            char     path[STORAGE_MAX_PATH_SIZE]={0};
            char     *linkpath = NULL; 			
            char     pathname[STORAGE_MAX_PATH_SIZE]={0}; 	 
#ifdef _STORAGE_ESATA_DEVICES_SUPPORTED
#if 0
            struct stat stat_buf; 
#endif
#endif      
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
                  errno = ENOMEM;			   
                  DBUG_RETURN(-1);
            }		 
            DBUG_PRINT_MEM("storage_devices_management_init", linkpath)

            memset(linkpath, 0, STORAGE_ABSOLUTE_PATH_SIZE);

            /*If a device is physically present,It will have an entry in sys file system.*/
            storage_get_name_from_path ( mass_storage_device_list[iter], pathname, STORAGE_MAX_PATH_SIZE);
            snprintf(path,STORAGE_MAX_PATH_SIZE,"/sys/block/%s/device",pathname);

            /*Get the abolute path of the device for sysfs entry*/
	     if(NULL != realpath(path, linkpath))		 
            {
               char * substring;

               DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
                     ("Absolute path of the device found.  device:[%s]  sysfs path:[%s] Absolute path:[%s]", \
                     mass_storage_device_list[iter],path, linkpath));

               /*Verify if the deive is of type USB. If it is a USB device then
                 it is a removable device otherwise it is an internal device.*/
               substring = strstr(linkpath, "usb");
               if (substring)
               {
                  DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
			("USB device. Removable and SCSI Passthrough flags are set."));
                  pXStoreDeviceInfo->features = XSTORE_DEVICE_FEATURE_REMOVABLE
                     | XSTORE_DEVICE_FEATURE_SCSI_PASSTHROUGH; 
                  /*SCSI Passthrough is applicable for only USB devices.*/
				  
                  /*CQ744467: storage helper shouldn't enumerate USB mass storage devices
				  if the project doesnt support USB*/				  
#if !defined(_STORAGE_USB_DEVICES_SUPPORTED)
                  DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
			("Device is a USB device. But _STORAGE_USB_DEVICES_SUPPORTED is not defined,  \
			so not enumerating USB mass storage device."));	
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
                  /*we are currently not making decisions based on port number. 
                     (i.e., SATA_PORT_NUMBER is not used currently) */
                  /*If project supports ESATA, then this internal Mass Storage Device 
                    is considered as Removable device.*/
                   DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
			("Project supports ESATA."));
#if 0 
                  /*we are currently not making decisions based on port number. 
                     (i.e., SATA_PORT_NUMBER is not used currently) */
                  storagestrcatmax(linkpath, "/scsi_device", STORAGE_MAX_PATH_SIZE);
                  storagestrcatmax(linkpath,SATA_PORT_NUMBER, STORAGE_MAX_PATH_SIZE);

                  ret = stat(linkpath, &stat_buf);
                  if (ret != 0)
                  {

                     DBUG_PRINT("xstore_format_partition", (" %s.  External SATA device. ",path));
                     pXStoreDeviceInfo->features |= XSTORE_DEVICE_FEATURE_REMOVABLE; 
                  }
                  else
                  {
                     DBUG_PRINT("xstore_format_partition", ("open %s success. Internal SATA device", path));

                  }
#else
                  /*we are currently not making decisions based on port number. 
                     (i.e., SATA_PORT_NUMBER is not used currently) */
                 /*If project supports ESATA, then this internal Mass Storage Device 
                    is considered as Removable device.*/
                  pXStoreDeviceInfo->features |= XSTORE_DEVICE_FEATURE_REMOVABLE; 
                   DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
			("Removable Flag is set.  The connected device [%s] is a ESATA device.",mass_storage_device_list[iter]));
#endif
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
            errno = ENOMEM;
            DBUG_RETURN(-1);
         }
         close(fd);

         /*Get the partition info for this device and add this into the Global device list*/
         ret = storage_partitions_management_update(pXStoreDeviceInfo);
         if (ret < 0)
         {
            DBUG_PRINT("storage_insert_mass_storage_deviceinfo", \
                  ("storage_partitions_management_update() failed errno = %d", errno));
            if(errno == ENOMEM)
                DBUG_RETURN(-1);            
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
listXStoreDeviceInfo * storage_remove_mass_storage_deviceinfo(listXStoreDeviceInfo * list)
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
int storage_get_name_from_path(const char *path, char *name, size_t len)
{
   char tmp[STORAGE_MAX_PATH_SIZE];
   char *n = NULL;

   DBUG_ENTER("storage_get_name_from_path");

   if (!path || !name || len == 0) {
      errno = EINVAL;
      DBUG_RETURN(-1);
   }
   memset(tmp, 0, STORAGE_MAX_PATH_SIZE);
   storagestrcpy(tmp, path);
   n = strrchr(tmp, '/');
   if (n == NULL) {
      errno = EINVAL;
      DBUG_RETURN(-1);
   }
   if (*(n+1) == '\0') {
      *n = '\0';
      n = strrchr(tmp, '/');
      if (n == NULL) {
         errno = EINVAL;
         DBUG_RETURN(-1);
      }
   }
   n++;
   storagestrcpymax(name, n, len);
   DBUG_RETURN(0);
}
#endif 

