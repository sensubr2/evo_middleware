/**
 * @file    storage_partition_session.c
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
 * @project         $project $
 * @component       $component $
 * @interface       $filename$
 * @identifier      $id   $
 * @creation        $date $
 * @author          $author $
 * @version         $revision $
 * @modification    $author:$$date:$$modtime:$
 *
 * @brief
 * 
 */

/*****************************************************************************/
/*** I N C L U D E S *********************************************************/ 
/*****************************************************************************/

/* posix headers */
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <stropts.h>
#include <errno.h>

/* private include */
#include <storage_priv.h>
#include <nds/xstring.h> /* for xstrlcpy */
/*****************************************************************************/
/*** E X T E R N *************************************************************/ 
/*****************************************************************************/
extern listXStoreDeviceInfo * myListXStoreDeviceInfo;
extern listXStorePartitionSessionId * myListXStorePartitionSessionId;
extern int32_t g_storageHelperApiInit;
extern pthread_mutex_t * g_storageGlobalMutexLock ;

/*****************************************************************************/
/*** G L O B A L *************************************************************/ 
/*****************************************************************************/

/*****************************************************************************/
/*** S T A T I C *************************************************************/ 
/*****************************************************************************/

/*****************************************************************************/
/*** P U B L I C  I N T E R F A C E ******************************************/ 
/*****************************************************************************/

/** @name Partition Editing Sessions

* Partition editing sessions are used to make changes to the partitions on a device.
* During a session, the client may create and delete partitions on the specified device, but shall not format, mount or unmount partitions. The client may create a new partition in any unused space on the device or in the space of a deleted partition.
* When completing the session, the client may commit or discard the changes.
*/


/**
 ******************************************************************
 * @brief Starts a partition session on a particular device.
 * Add a new session ID and diskInfo as an entry into session List.
 * Read all the partition info of the disk into this diskInfo structure. 
 * Later in other partitioning sessions, session list entry's session id
 * and diskInfo is used for partitioning.
 *
 *
 * @param[in]  device    - The name of the device
 * @param[out] sessionId - The handle to the editing session
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_start_partition_session(
      const DeviceName device,
      XStorePartitionSessionId * const sessionId)
{
   int32_t ret;
   listXStoreDeviceInfo * devListElem = NULL;
   XStoreDeviceInfo * devInfoElem = NULL;
   storageDiskInfo * storageDiskInfoElem = NULL;
   listXStorePartitionSessionId * listXStorePartitionSessionIdTmp = NULL;

   DBUG_ENTER("xstore_start_partition_session");

   if (g_storageHelperApiInit != 1)
   {
      DBUG_PRINT("xstore_start_partition_session", ("Storage Helper API has not been initialised"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */  

   /*Get the device info from the Global device list searched by device name*/
   devInfoElem = listXStoreDeviceInfo_findElemByName(myListXStoreDeviceInfo, device);
   if (devInfoElem == NULL)
   {
      DBUG_PRINT("xstore_start_partition_session", ("no such device"));
      set_errno(ENODEV);
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

      DBUG_RETURN(-1);
   }

   if((devInfoElem->features & XSTORE_DEVICE_NOT_PARTITIONABLE) == XSTORE_DEVICE_NOT_PARTITIONABLE)
   {
      DBUG_PRINT("xstore_start_partition_session", ("%s is XSTORE_DEVICE_FEATURE_NOT_PARTITIONABLE -> features[0x%X]",
                device.name, devInfoElem->features));
      set_errno(EINVAL);
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

      DBUG_RETURN(-1);
   }
   
   /*TBD: no need for this for loop*/
   for (devListElem = myListXStoreDeviceInfo ; \
         (devListElem != NULL) && (devListElem->deviceElem != devInfoElem) ; \
         devListElem = devListElem->devNext){}

   /* duplicate disk info paramaters for the sessionId created */
   /* TO DO this : use devListElem */
   storageDiskInfoElem = (storageDiskInfo *)STORAGE_MALLOC(sizeof(storageDiskInfo));
   if (storageDiskInfoElem == NULL)
   {
      DBUG_PRINT("xstore_start_partition_session", ("malloc() failed, errno = %d", errno));
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

      DBUG_RETURN(-1);
   }
   DBUG_PRINT_MEM("xstore_start_partition_session", storageDiskInfoElem);
   memset(storageDiskInfoElem, 0, sizeof(storageDiskInfo));

   /* copy from devListElem->storageDiskInfoPerDevice to storageDiskInfoElem */
   /*ret = storage_copy_disk_info(storageDiskInfoElem, devListElem->storageDiskInfoPerDevice);*/

#if 0   
   strncpy(storageDiskInfoElem->deviceName, devInfoElem->device.name, (size_t)devInfoElem->device.length);
   storageDiskInfoElem->deviceName[devInfoElem->device.length + 1] = 0; /* MISRA happy */
#else
    xstrlcpy(storageDiskInfoElem->deviceName,devInfoElem->device.name,/*STORAGE_DEVICE_PATH_MAX*/ devInfoElem->device.length);
#endif
#if defined (_STORAGE_LINUX) || defined (_STORAGE_WIN32)
   ret = storage_disk_partitions_read(storageDiskInfoElem);
   if (ret < 0)
   {
      DBUG_PRINT("xstore_start_partition_session", ("storage_disk_partitions_read() failed"));
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */


      STORAGE_FREE( storageDiskInfoElem );
      storageDiskInfoElem = NULL;

      DBUG_RETURN(-1);
   }
#endif 

   /* get the handle of the sessionId */
   /* to do this, insert the disk info structure in session list */
   /* the sessionId is equal to the position in the session list */
   myListXStorePartitionSessionId = listXStorePartitionSessionId_insert_elem(myListXStorePartitionSessionId, 
                                                                             storageDiskInfoElem);

   /*If the storageDiskInfoElem is succesfully added into the list,we can retreive the list element*/
   for (listXStorePartitionSessionIdTmp = myListXStorePartitionSessionId ;  \
         (listXStorePartitionSessionIdTmp != NULL) && \
         (listXStorePartitionSessionIdTmp->storageDiskInfoPerSession != storageDiskInfoElem);   \
         listXStorePartitionSessionIdTmp = listXStorePartitionSessionIdTmp->sessionNext)
   {
       /* Do nothing */
   }

   /*List element is NULL means storageDiskInfoElem is not added to the list.*/
   if (listXStorePartitionSessionIdTmp == NULL)
   {
      DBUG_PRINT("xstore_start_partition_session", ("error in sessionId list"));
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */
      /*Added errno for WP212*/
      set_errno(EINVAL);

      DBUG_RETURN(-1);
   }

   /*read the sessionId from the list element*/

   *sessionId = listXStorePartitionSessionIdTmp->sessionId;

   DBUG_PRINT("xstore_start_partition_session", ("INFO## sessionId:[%lu] created for Device name:[%s]",\
            *sessionId, device.name));

   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */


   DBUG_RETURN(0);
}

/**
 ******************************************************************
 *
 * @brief finishes the partition session. Updated buffered (RAM) MBR/EBR
 * (present inside disk info structure) is written to on-disk MBR/EBR,
 * if client wants to commit the changes.
 * Otherwise discards writing to the disk.
 *
 * @param[in]  sessionId - The handle of the session
 * @param[out] commit    - Discard/commit all changes
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_finish_partition_session(
      const XStorePartitionSessionId sessionId,
      const int commit)
{
   int32_t ret = 0;
   storageDiskInfo * storageDiskInfoElem = NULL;
   DeviceName deviceNameElem;
   XStoreDeviceInfo * devInfoElem;

   DBUG_ENTER("xstore_finish_partition_session");

   if (g_storageHelperApiInit != 1)
   {
      DBUG_PRINT("xstore_finish_partition_session", ("Storage Helper API has not been initialised"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   DBUG_PRINT("xstore_finish_partition_session", ("INFO##    INPUT## SessionID:[%lu] IsCommit:[%d] ", sessionId, commit));

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */  

   storageDiskInfoElem = listXStorePartitionSessionId_findElemByNum(myListXStorePartitionSessionId, sessionId);
   if (storageDiskInfoElem == NULL)
   {
      DBUG_PRINT("xstore_finish_partition_session", ("no such sessionId"));
      set_errno(EINVAL);
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

      DBUG_RETURN(-1);
   }

   if (commit == XSTORE_PARTITION_SESSION_COMMIT)
   {

#if defined (_STORAGE_LINUX) || defined (_STORAGE_WIN32)
      ret = storage_write_table(storageDiskInfoElem);
      if (ret < 0)
      {
         DBUG_PRINT("xstore_finish_partition_session", ("storage_write_table() failed"));
         /*Added errno for WP212*/
         /*errno will be set appropriately*/
         ret = storage_mutex_unlock(g_storageGlobalMutexLock);
         ret = ret; /*Avoid MISARA Warning */
         DBUG_RETURN(-1);
      }
#endif 
      deviceNameElem.name = (char *)STORAGE_MALLOC(strlen(storageDiskInfoElem->deviceName) + 1U);
      if (deviceNameElem.name == NULL)
      {
         DBUG_PRINT("xstore_finish_partition_session", ("malloc() failed, errno = %d", errno));
         ret = storage_mutex_unlock(g_storageGlobalMutexLock);
         ret = ret; /*Avoid MISARA Warning */

         set_errno(ENOMEM);
         DBUG_RETURN(-1);
      }
      DBUG_PRINT_MEM("xstore_finish_partition_session", deviceNameElem.name);

      strcpy(deviceNameElem.name, storageDiskInfoElem->deviceName);
      deviceNameElem.length = (uint32_t)strlen(storageDiskInfoElem->deviceName) + 1U;
      devInfoElem = listXStoreDeviceInfo_findElemByName(myListXStoreDeviceInfo, deviceNameElem);

      /* Before updating the partition info list,             */
      /* we have to delete the partition info list linked to the device  */
      if (devInfoElem != NULL)
      {
         myListXStoreDeviceInfo = listXStorePartitonInfo_delete(myListXStoreDeviceInfo, devInfoElem);
      }

      STORAGE_FREE(deviceNameElem.name);

      /* Then update the partition list */
      ret = storage_partitions_management_update(devInfoElem);
      if (ret < 0)
      {
         DBUG_PRINT("xstore_finish_partition_session", ("storage_partitions_management_update() failed"));
      }
   }

   /* free memory even if table writing has failed */
   myListXStorePartitionSessionId = listXStorePartitionSessionId_remove_elem(myListXStorePartitionSessionId, 
                                                                             storageDiskInfoElem);

   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   DBUG_RETURN(ret);
}

/**
 ******************************************************************
 *
 * @brief Creates a new partition. SessionId and partition info(i.e 
 * partition start/end sector, type) are passed to this function. From
 * session list, diskInfo(which holds on-disk's current partition info) 
 * corresponding to sessionID is retrieved and new partition information
 * is added into this diskInfo structure. In later functions, when client
 * wants to finish partition, diskInfo is written to on-disk MBR/EBR.
 *
 *
 * @param[in]  sessionId - The partition editing session
 * @param[out] partition - Data of partition to be created
 *
 * @see storage_new_partition(), storage_add_partition()
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_create_partition(
      const XStorePartitionSessionId sessionId,
      XStorePartitionInfo * const partition)
{
   int32_t ret;
   storageDiskInfo * storageDiskInfoElem = NULL;

   DBUG_ENTER("xstore_create_partition");

   if (g_storageHelperApiInit != 1)
   {
      DBUG_PRINT("xstore_create_partition", ("Storage Helper API has not been initialised"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   if (partition->device.name == NULL)
   {
      DBUG_PRINT("xstore_create_partition", ("memory for partition name is not allocated"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   DBUG_PRINT("xstore_create_partition", ("INFO##    INPUT## SessionID:[%lu]", sessionId));
   DBUG_PRINT("xstore_create_partition", ("INFO##    INPUT## Create partition for the parameters:"));
   Display_XStorePartitionInfo(partition);

   if ((xint64_t_high(&(partition->startSector)) > 0))
   {
      DBUG_PRINT("xstore_create_partition", ("partitioning does not support 64-bits"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   if ((xint64_t_high(&(partition->numSectors)) > 0))
   {
      DBUG_PRINT("xstore_create_partition", ("partitioning does not support 64-bits"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */  

   storageDiskInfoElem = listXStorePartitionSessionId_findElemByNum(myListXStorePartitionSessionId, sessionId);
   if (storageDiskInfoElem == NULL)
   {
      DBUG_PRINT("xstore_create_partition", ("no such sessionId"));
      set_errno(EINVAL);
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

      DBUG_RETURN(-1);
   }

#if defined (_STORAGE_LINUX) || defined (_STORAGE_WIN32)
   ret = storage_new_partition(partition, storageDiskInfoElem);
   if (ret < 0)
   {
      DBUG_PRINT("xstore_create_partition", ("storage_new_partition() failed"));
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

      DBUG_RETURN(-1);
   }
#else
   partition ->device.name = partition ->device.name; /*AVOID MISARA*/
#endif 

   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   DBUG_RETURN(0);
}

/**
 ******************************************************************
 *
 * @brief Deletes a partition. SessionId and partition number are passed
 * to this function. From session list, diskInfo(which holds on-disk's 
 * current partition info) corresponding to sessionID is retrieved and
 * specified partition information is deleted from this structure.
 * In later functions, when client wants to finish partition, 
 * diskInfo is written to on-disk MBR/EBR.
 *
 *
 * @param[in]  sessionId - The partition editing session
 * @param[out] partition - Data of partition to be deleted
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_delete_partition(
      const XStorePartitionSessionId sessionId,
      const XStorePartitionInfo * const partition)
{
   int32_t ret, delPart = -1;
   storageDiskInfo * storageDiskInfoElem = NULL;
   char * partitionIndex = NULL;

   DBUG_ENTER("xstore_delete_partition");

   if (g_storageHelperApiInit != 1)
   {
      DBUG_PRINT("xstore_delete_partition", ("Storage Helper API has not been initialised"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   if (partition->device.name == NULL)
   {
      DBUG_PRINT("xstore_delete_partition", ("memory for partition name is not allocated"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   DBUG_PRINT("xstore_delete_partition", ("INFO##    INPUT## SessionID:[%lu]", sessionId));
   DBUG_PRINT("xstore_delete_partition", ("INFO##    INPUT## Delete partition with the parameters:"));
   Display_XStorePartitionInfo(partition);

   if ((xint64_t_high(&(partition->numSectors)) > 0))
   {
      DBUG_PRINT("xstore_delete_partition", ("partitioning does not support 64-bits"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   if ((xint64_t_high(&(partition->startSector)) > 0))
   {
      DBUG_PRINT("xstore_delete_partition", ("partitioning does not support 64-bits"));
      /*Added errno for WP212*/
      set_errno(EINVAL);
      DBUG_RETURN(-1);
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */  

   storageDiskInfoElem = listXStorePartitionSessionId_findElemByNum(myListXStorePartitionSessionId, sessionId);
   if (storageDiskInfoElem == NULL)
   {
      DBUG_PRINT("xstore_delete_partition", ("no such sessionId"));
      set_errno(EINVAL);
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

      DBUG_RETURN(-1);
   }

   if (strncmp(partition->device.name, storageDiskInfoElem->deviceName, strlen(storageDiskInfoElem->deviceName)) != 0)
   {
      DBUG_PRINT("xstore_delete_partition", ("partition name does not match with device name session"));
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

      DBUG_RETURN(-1);
   }

#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
   /* MMC block partition naming convention a bit different from mass stoarge device */
   if(strstr(partition->device.name, "mmc"))
   {
      partitionIndex = ((partition->device.name + strlen(storageDiskInfoElem->deviceName)) + 1U);
   }
   else
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */
   {
      partitionIndex = ((partition->device.name + strlen(storageDiskInfoElem->deviceName)));
   }
   
   delPart = atoi(partitionIndex);
   if (delPart <= 0)
   {
      DBUG_PRINT("xstore_delete_partition", ("partition name invalid partition[%s] deviceName[%s] partIndex[%c]",
                  partition->device.name,
                  (storageDiskInfoElem->deviceName),
                  *(partitionIndex)));
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

      DBUG_RETURN(-1);
   }

#if defined (_STORAGE_LINUX) || defined (_STORAGE_WIN32)
   ret = storage_delete_partition(delPart - 1, storageDiskInfoElem);
   if (ret < 0)
   {
      DBUG_PRINT("xstore_delete_partition", ("storage_delete_partition() failed"));
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

      DBUG_RETURN(-1);
   }
#endif

   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   DBUG_RETURN(0);
}

