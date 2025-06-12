/**
 * @file    storage_init.c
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
 
/**
 * @mainpage Storage Helper API Reference
 *
 * @section intro Introduction
 * Storage Helper library is part of FUSIONOS interface which provides api's for the client
 * in an Operating System independent manner.
 *
 * The Storage Helper API library uses calls to the underlying native operating system
 * to provide the required functionality.
 *
 * @section features Library Features
 * The functionality offered by the API library is:
 *  - Storage Device Discovery
 *  - Storage Device Partition Management.
 *  - Power Management
 *  - Command Passthrough
 *
 * @section Implementation
 *
 * @section Thread Safety.
 * All functions provided in the API library shall be serialised, unless explicitly stated
 * in the description section for a specific group of functions.
 *
 * The functionality of this API library shall be provided in the form of a library,
 * bound to a single Fusion-OS Client process. Any other client process requiring this functionality
 * shall access it through this Client process using an inter process communication mechanism.
 *
 * @section transactionModel Transaction Model
 * All the functions of this API library shall be transactional. They shall complete successfully or fail
 * gracefully, maintaining the pre-call state.
 *
 * @section memoryModel Memory Model
 * The client shall be responsible for allocating and freeing any arrays or memory buffers supplied
 * to the API library.
 * The API library shall never pass a pointer to memory that it has allocated back to the client.
 * The API library shall never modify the client supplied memory pointer.
 *
 * @section errorhandling Error Handling
 * Parameter checking is not required to be done by any function in this library except where
 * explicitly mentioned. The clients of this API library can be trusted. If a client passes an invalid
 * parameters to the function, the behavior is undefined.
 *
 * @section msglog Debug Message Logging
 * Storage Helper library shall output the debug messages on the console. It uses the standard printf calls
 * to dump the debug messages.
 *
 * @section limitations Limitations
 *
 */
/*****************************************************************************/
/*** I N C L U D E S *********************************************************/
/*****************************************************************************/
/* posix headers */

/* private include */
#include <storage_priv.h>

/*****************************************************************************/
/*** G L O B A L *************************************************************/
/*****************************************************************************/
/**
*@brief Global Device List. Information about all devices connected to the box is
* maintained in this list. 
*/
listXStoreDeviceInfo * myListXStoreDeviceInfo = NULL;

/**
*@brief Partition session list. Each entry in the list contain session id and diskInfo.
*As partitioning is done in steps, session id is used to refer to same diskInfo
*in the entire partitioning session.
*/
listXStorePartitionSessionId * myListXStorePartitionSessionId = NULL;

/**
*@brief This tells that API init is called. Some API depend on API init before
*they are called.
*/
int32_t g_storageHelperApiInit = 0;

/**
*@brief Global mutex to avoid critical section problems, if client runs in muliple 
*threads
*/
pthread_mutex_t * g_storageGlobalMutexLock = NULL;

/*****************************************************************************/
/*** S T A T I C *************************************************************/
/*****************************************************************************/
/* Signature and version of the ICD implemented */
#if 0
static const char __storage_signature[] = "#@$_storage_spec_version_V1I4A0";
static const char __utilities_signature[] = "#@$_utilities_spec_version_V1I5A0";
#endif 

/* Date Format: DD-MONTH-YYYY */
static const char _storage_last_updated_date[] = "10-Sep-2012"; /**< @brief Storage Helper baseline Date */
static const char _storage_baseline[] = "OS4.1.85"; /**< @brief Storage Helper baseline Version */

/*****************************************************************************/
/*** P U B L I C  I N T E R F A C E ******************************************/
/*****************************************************************************/
/**
 ******************************************************************
 * @brief initialises the Storage API library.
 * It opens all connected devices and creats a device list with
 * device and partition information.
 *
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_initialise(void)
{
   int32_t ret;

   DBUG_ENTER("xstore_initialise");
   DBUG_PRINT("xstore_initialise", ("INFO## last updated date:[%s]", _storage_last_updated_date));

   DBUG_PRINT("xstore_initialise", ("INFO## STORAGE_HELPER Baseline:[%s] ", _storage_baseline));
   
   DBUG_PRINT("xstore_initialise",("STORAGE_PLATFORM = %s",_STORAGE_PLATFORM));
   DBUG_PRINT("xstore_initialise",("STORAGE_FLASH_SUPPORT = %s",_STORAGE_FLASH_SUPPORT));
   DBUG_PRINT("xstore_initialise",("STORAGE_MTD_PARTITION = %s",_STORAGE_MTD_PARTITION));
   DBUG_PRINT("xstore_initialise",("STORAGE_ESATA_DEFINED = %s",_STORAGE_ESATA_DEFINED));
   DBUG_PRINT("xstore_initialise",("STORAGE_USB_DEFINED = %s",_STORAGE_USB_DEFINED));
   DBUG_PRINT("xstore_initialise",("STORAGE_ESATA_PROFILE = %s",_STORAGE_ESATA_PROFILE));
   DBUG_PRINT("xstore_initialise",("STORAGE_USB_PROFILE = %s",_STORAGE_USB_PROFILE));
   DBUG_PRINT("xstore_initialise",("STORAGE_PLATFORM_ARCH = %s",_STORAGE_PLATFORM_ARCH));
   DBUG_PRINT("xstore_initialise",("STORAGE_NVRAMFS_VERSION = %s",_STORAGE_NVRAMFS_VERSION));
   DBUG_PRINT("xstore_initialise",("STORAGE_OS = %s",_STORAGE_OS));
   DBUG_PRINT("xstore_initialise",("STORAGE_NVRAM_FILE = %s",_STORAGE_NVRAM_FILE));

   
   if (g_storageHelperApiInit != 0)
   {
      DBUG_PRINT("xstore_initialise", ("Storage helper API has already been initialised"));
      DBUG_RETURN(-1);
   }

   if (g_storageGlobalMutexLock == 0U)
   {
      g_storageGlobalMutexLock = storage_mutex_create();
      if (g_storageGlobalMutexLock == 0U)
      {
         DBUG_PRINT("xstore_initialise", ("storage_mutex_create() failed"));
         DBUG_RETURN(-1);
      }
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */  

   ret = storage_devices_management_init();
   if (ret < 0)
   {
      DBUG_PRINT("xstore_initialise", ("storage_devices_management_init() failed"));

      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */


      DBUG_RETURN(-1);
   }

   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */


   g_storageHelperApiInit = 1;

   DBUG_RETURN(0);
}

/**
 ******************************************************************
 * @brief terminates the Storage API library. It delets
 * the device list(which contains all connected devices information).
 *
 *
 *
 *******************************************************************
 */
void xstore_terminate(void)
{
   int32_t ret = 0;

   DBUG_ENTER("xstore_terminate");

   if (g_storageHelperApiInit != 1)
   {
      DBUG_PRINT("xstore_terminate", ("Storage helper API has not been initialised"));
      DBUG_VOID_RETURN;
   }

   ret = storage_mutex_lock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */  

   listXStoreDeviceInfo_delete(myListXStoreDeviceInfo);
   myListXStoreDeviceInfo = NULL;

   listXStorePartitionSessionId_delete(myListXStorePartitionSessionId);
   myListXStorePartitionSessionId = NULL;

   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   g_storageHelperApiInit = 0;

   ret = storage_mutex_destroy(g_storageGlobalMutexLock);
   g_storageGlobalMutexLock = NULL;

   DBUG_VOID_RETURN;
}

/**
 ******************************************************************
 *
 * @brief returns the file systems supported
 * by the project.
 *
 * @param[out] features - features supported by the API library
 *
 *
 *******************************************************************
 */
void xstore_get_features(uint32_t * const features)
{
	
   DBUG_ENTER("xstore_get_features");
	
   if (g_storageHelperApiInit != 1)
   {
      DBUG_PRINT("xstore_get_features", ("Storage helper API has not been initialised"));
      DBUG_VOID_RETURN;
   }

#if defined (_STORAGE_CROSSNT) || defined (_STORAGE_WIN32) || \
      defined (_STORAGE_LINUX_INTEL_NATIVE) 
   *features = XSTORE_FEATURE_FS_MHFFS |       \
               XSTORE_FEATURE_FS_MHNVRAMFS |   \
               XSTORE_FEATURE_FS_NFS;
#elif defined (_STORAGE_LINUX)
   *features = XSTORE_FEATURE_FS_EXT_GENERIC |        \
               XSTORE_FEATURE_FS_XTV |         \
               XSTORE_FEATURE_FS_XTV_SECTOR |  \
               XSTORE_FEATURE_FS_MHSBFS |      \
               XSTORE_FEATURE_FS_MHNVRAMFS |   \
               XSTORE_FEATURE_FS_NFS | \
			   XSTORE_FEATURE_SMART_ATTRIBUTES;
#if defined (_STORAGE_LINUX_FLASH)             
   *features = *features | \
			   XSTORE_FEATURE_FS_JFFS2 | \
               XSTORE_FEATURE_FS_YAFFS | \
		       XSTORE_FEATURE_FS_UBIFS;       
#endif 
#else
   *features = 0;
#endif

   DBUG_VOID_RETURN;
}


