/**
 ******************************************************************
 *
 * @file storage_common.c
 *
 *  Project Name        : FusionOS
 *  Task/Module Name    : 
 *
 *  Copyright (c) 2007  : NDS Limited
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *
 * @author  Bruno Giordano 
 *
 ******************************************************************
 */

/*****************************************************************************/
/*** I N C L U D E S *********************************************************/ 
/*****************************************************************************/
/* posix headers */
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>
#include <errno.h>

/* storage headers */
#include <storage_priv.h>

#include <stdio.h> /*needed for sprintf*/


#if defined (_STORAGE_MEM_HELP)
int32_t storage_mem_counter = 0;
#endif

/* define */
#if defined (_HAVE_LONG_LONG)
#define _STORAGE_LLONG_MAX  (9223372036854775807ULL)
#endif

/**
 *Implementation constants
 */
static char * default_paths[] = {
   "/NDS/bin/",
   "/bin/",
   "/sbin/",
   "/usr/bin/",
   "/usr/sbin/",
   NULL
};

/* Implementation functions */
/**
 * @brief Searches for the path of the utility and returns the path
 */
char * storage_tool_research(const char * tool, const char * extension, size_t globalToolSize)
{
   int32_t ret;
   size_t pathSize;
   int32_t iter = 0;
   char * path;
   struct stat statbuf;

   DBUG_ENTER("storage_tool_research");

   /* Use the max size to allocate */
   pathSize = strlen("/usr/sbin/") + globalToolSize + 1U;
   path = (char *)STORAGE_MALLOC(pathSize);
   if (path == NULL)
   {
      DBUG_PRINT("storage_tool_research", ("malloc() failed!"));
      DBUG_RETURN(NULL);
   }
   DBUG_PRINT_MEM("storage_tool_research", path);

   while (default_paths[iter] != NULL)
   {
      memset(path, 0, pathSize);
#if 1
      sprintf(path, default_paths[iter]);
      sprintf(path + strlen(path), tool);
#else
      /* for now lets use, sprintf. We can address sprintf issue later */
      memcpy(path,default_paths[iter],strlen(default_paths[iter])); 
      memcpy(path + strlen(path), tool, strlen(tool));
#endif
      if (extension != NULL)
      {
#if 1
         sprintf(path + strlen(path), extension);
#else
         memcpy(path + strlen(path), extension, strlen(extension));
#endif
      }
      ret = stat(path, &statbuf);
      if (ret == 0)
      {
         DBUG_PRINT("storage_tool_research", ("%s found!", path));
         /* Return the exec path without extension */
         memset(path, 0, pathSize);
#if 1
         sprintf(path, default_paths[iter]);
         sprintf(path + strlen(path), tool);
#else
         
         memcpy(path,default_paths[iter],strlen(default_paths[iter])); 
         memcpy(path + strlen(path), tool, strlen(tool));
#endif
         DBUG_RETURN(path);
      }
      iter++;
   }
   if (extension == NULL)
   {
      DBUG_PRINT("storage_tool_research", ("%s not found", tool));
   }
   else
   {
      DBUG_PRINT("storage_tool_research", ("%s%s not found", tool, extension));
   }
   STORAGE_FREE(path);
   DBUG_RETURN(NULL);
}

/**
 * @brief convert unsigned long long to long long
 */
__storage_int64_t storage_ull2ll_compliant(__storage_uint64_t num)
{
   __storage_int64_t int64ret;

   DBUG_ENTER("storage_ull2ll_compliant");

#if defined (_HAVE_LONG_LONG)
#if defined (_STORAGE_WIN32)
   int64ret = (__storage_int64_t)num;
#else
   if (num <= _STORAGE_LLONG_MAX)
   {
      int64ret = (__storage_int64_t)num;
   }
   else
   {
      int64ret = 0;
   }
#endif
#else
   int64ret.low = num.low;
   if (num.high <= LONG_MAX)
   {
      int64ret.high = (int32_t)num.high;
   }
   else
   {
      int64ret.high = 0;
      int64ret.low = 0;
   }
#endif
   DBUG_RETURN(int64ret);
}

/* mutex functions */
/**
 * @brief creates a mutex
 */
pthread_mutex_t * storage_mutex_create(void)
{
   int ret;
   pthread_mutex_t * mtx = NULL;
   DBUG_ENTER("storage_mutex_create");
   mtx = (pthread_mutex_t *)STORAGE_MALLOC(sizeof(pthread_mutex_t));
   if (mtx == NULL)
   {
      DBUG_PRINT("storage_mutex_create", ("malloc() failed"));
      DBUG_RETURN(0U);
   }
   DBUG_PRINT_MEM("storage_mutex_create", mtx);
   ret = pthread_mutex_init(mtx, NULL);
   ret = ret; /*Avoid MISARA Warning */

   DBUG_RETURN(mtx);
}

/**
 * @brief Removes the mutex
 */
int32_t storage_mutex_destroy(pthread_mutex_t * mutexId)
{
   int ret;

   DBUG_ENTER("storage_mutex_destroy");
   ret = pthread_mutex_destroy(mutexId);
   ret = ret; /*Avoid MISARA Warning */
   STORAGE_FREE(mutexId);
   DBUG_RETURN(0);
}

/**
 * @brief Lock the mutex
 */
int32_t storage_mutex_lock(pthread_mutex_t * mutexId)
{
   DBUG_ENTER("storage_mutex_lock");
   DBUG_RETURN((int32_t)pthread_mutex_lock(mutexId));
}

/**
 * @brief Unlock the mutex
 */
int32_t storage_mutex_unlock(pthread_mutex_t * mutexId)
{
   DBUG_ENTER("storage_mutex_unlock");
   DBUG_RETURN((int32_t)pthread_mutex_unlock(mutexId));
}

/* list functions */
/**
 * @brief Insert XStoreDeviceInfo at the start of global device list
 */
listXStoreDeviceInfo * listXStoreDeviceInfo_insert_start(listXStoreDeviceInfo * list, XStoreDeviceInfo * newElem)
{
   listXStoreDeviceInfo * newList;

   DBUG_ENTER("listXStoreDeviceInfo_insert_start");
   newList = (listXStoreDeviceInfo *)STORAGE_MALLOC(sizeof(listXStoreDeviceInfo));
   if (newList == NULL)
   {
      DBUG_PRINT("listXStoreDeviceInfo_insert_start", ("malloc() failed"));
      DBUG_RETURN(NULL);
   }
   DBUG_PRINT_MEM("listXStoreDeviceInfo_insert_start", newList);
   memset(newList, 0, sizeof(listXStoreDeviceInfo));
   newList->deviceElem = newElem;
   newList->devNext = list;
   DBUG_RETURN(newList);
}

/**
 * @brief Remove XStoreDeviceInfo present at the start of global device list
 */
listXStoreDeviceInfo * listXStoreDeviceInfo_remove_first(listXStoreDeviceInfo * list)
{
   listXStoreDeviceInfo * listTmp;

   DBUG_ENTER("listXStoreDeviceInfo_remove_first");
   if (list != NULL)
   {
      listTmp = list->devNext;

      /* delete all partitions and free memory linked to the first XStoreDeviceInfo */
      list = listXStorePartitonInfo_delete(list, list->deviceElem);

      STORAGE_FREE(list->deviceElem->device.name);
      STORAGE_FREE(list->deviceElem);
      STORAGE_FREE(list);
      DBUG_RETURN(listTmp);
   }
   else
   {
      DBUG_RETURN(NULL);
   }
}

/**
 * @brief Insert XStoreDeviceInfo at the end of global device list
 */
listXStoreDeviceInfo * listXStoreDeviceInfo_insert_end(listXStoreDeviceInfo * list, XStoreDeviceInfo * newElem)
{
   listXStoreDeviceInfo * newList;
   listXStoreDeviceInfo * listMove;

   DBUG_ENTER("listXStoreDeviceInfo_insert_end");
   newList = (listXStoreDeviceInfo *)STORAGE_MALLOC(sizeof(listXStoreDeviceInfo));
   if (newList == NULL)
   {
      DBUG_PRINT("listXStoreDeviceInfo_insert_end", ("malloc() failed. errno = %d",errno));
      DBUG_RETURN(NULL);
   }
   DBUG_PRINT_MEM("listXStoreDeviceInfo_insert_end", newList);
   memset(newList, 0, sizeof(listXStoreDeviceInfo));
   newList->deviceElem = newElem;
   newList->devNext = NULL;

   if (list == NULL)
   {
      DBUG_RETURN(newList);
   }
   else
   {
      for (listMove = list ; listMove->devNext != NULL ; listMove = listMove->devNext)
      {
         /*do nothing*/
      }
      listMove->devNext = newList;
      DBUG_RETURN(list);
   }
}

/**
 * @brief Remove XStoreDeviceInfo from global device list
 */
listXStoreDeviceInfo * listXStoreDeviceInfo_remove_elem(listXStoreDeviceInfo * list, const XStoreDeviceInfo * removeElem)
{
   listXStoreDeviceInfo * listMove;
   listXStoreDeviceInfo * listMovePrev;
   listXStoreDeviceInfo * listTmp;
   uint32_t iter;

   DBUG_ENTER("listXStoreDeviceInfo_remove_elem");
   listMovePrev = NULL;   
   listMove = list; 	  
   while(listMove != NULL)
   {
      if(listMove->deviceElem == removeElem)
      {
         break;
      }
	  
      listMovePrev = listMove;
      listMove = listMove->devNext;
   }
   
   if (listMove == NULL)
   {
      /* removeElem does not exist */
      DBUG_RETURN(list);
   }
   else
   {
      if (listMovePrev == NULL)
      {
         /* pas d'element avant, on etait le permier */
         /* on conserve l'element suivant            */
         listTmp = listMove->devNext;
         /* on libere la memoire de l'element que l'on devait trouver */
         STORAGE_FREE(listMove->deviceElem->device.name);

         if (listMove->deviceElem->deviceType == XSTORE_STORAGE_TYPE_MASS_STORAGE) 
         {
            for (iter = 3U; iter < (uint32_t)MAX_PARTITIONS ; iter++)
            {
               if (listMove->storageDiskInfoPerDevice->diskBuffer[iter] != NULL)
               {
                  STORAGE_FREE(listMove->storageDiskInfoPerDevice->diskBuffer[iter]);
               }
            }
            STORAGE_FREE(listMove->storageDiskInfoPerDevice);
         }
         STORAGE_FREE(listMove->deviceElem);
         STORAGE_FREE(listMove);
         /* l'element suivant devient le premier de la liste */
         DBUG_RETURN(listTmp);
      }
      else
      {
         /* l'element d'avant indique maintenant le suivant          */
         /* de l'element trouve (on cours circuite l'element trouve) */
         listMovePrev->devNext = listMove->devNext;
         /* on libere l'element trouve */
         STORAGE_FREE(listMove->deviceElem->device.name);

         if ((listMove->deviceElem->deviceType == XSTORE_STORAGE_TYPE_MASS_STORAGE))
         {
            for (iter = 3U ; iter < (uint32_t)MAX_PARTITIONS ; iter++)
            {
               if (listMove->storageDiskInfoPerDevice->diskBuffer[iter] != NULL)
               {
                  STORAGE_FREE(listMove->storageDiskInfoPerDevice->diskBuffer[iter]);
               }
            }
            STORAGE_FREE(listMove->storageDiskInfoPerDevice);
         }
         STORAGE_FREE(listMove->deviceElem);
         STORAGE_FREE(listMove);
         /* le premier de la liste n'a pas change */
         DBUG_RETURN(list);
      }
   }
}

/**
 * @brief Remove global device list
 */
void listXStoreDeviceInfo_delete(listXStoreDeviceInfo * list)
{
   DBUG_ENTER("listXStoreDeviceInfo_delete");
   while (list != NULL)
   {
      list = listXStoreDeviceInfo_remove_first(list);
   }
   DBUG_VOID_RETURN;
}

/**
 * @brief Return size of global device list
 */
uint32_t listXStoreDeviceInfo_getSize(listXStoreDeviceInfo * list)
{
   uint32_t n = 0U;
   listXStoreDeviceInfo * listMove;

   DBUG_ENTER("listXStoreDeviceInfo_getSize");
   if (list != NULL)
   {
      n = 1U;
      for (listMove = list ; listMove->devNext != NULL ; (listMove = listMove->devNext))
      {
      	n++;
         /*do nothing*/
      }
   }
   DBUG_RETURN(n);
}

/**
 * @brief Search by device Number in global device list to return corresponding XStoreDeviceInfo.
 */
XStoreDeviceInfo * listXStoreDeviceInfo_findElemByNum(listXStoreDeviceInfo * list, uint32_t deviceNum)
{
   uint32_t iter = 0U;
   listXStoreDeviceInfo * listTmp = list;

   DBUG_ENTER("listXStoreDeviceInfo_findElemByNum");
   while (listTmp != NULL)
   {
      if (iter == deviceNum)
      {
         DBUG_RETURN (listTmp->deviceElem);
      }
      listTmp = listTmp->devNext;
      iter++;
   }
   DBUG_RETURN (NULL);
}

/**
 * @brief Search by partition name in global device list to return corresponding XStoreDeviceInfo.
 */

XStoreDeviceInfo * listXStoreDeviceInfo_findElemByPartitionName(listXStoreDeviceInfo * list, DeviceName device)
{
   listXStoreDeviceInfo * listTmp = list;

   DBUG_ENTER("listXStoreDeviceInfo_findElemByPartitionName");
   while (listTmp != NULL)
   {
      if (NULL != strstr(device.name,listTmp->deviceElem->device.name))
      {
         DBUG_RETURN (listTmp->deviceElem);
      }
      listTmp = listTmp->devNext;
   }
   DBUG_RETURN (NULL);
}

/**
 * @brief Search by device name in global device list to return corresponding XStoreDeviceInfo.
 */

XStoreDeviceInfo * listXStoreDeviceInfo_findElemByName(listXStoreDeviceInfo * list, DeviceName device)
{
   listXStoreDeviceInfo * listTmp = list;

   DBUG_ENTER("listXStoreDeviceInfo_findElemByName");
   while (listTmp != NULL)
   {
      if (0 == strncmp(listTmp->deviceElem->device.name, device.name, (size_t)device.length))
      {
         DBUG_RETURN (listTmp->deviceElem);
      }
      listTmp = listTmp->devNext;
   }
   DBUG_RETURN (NULL);
}

/**
 * @brief Insert XStorePartitionInfo for the corresponding device in the global device list
 */
listXStoreDeviceInfo * listXStorePartitonInfo_insert_end(listXStoreDeviceInfo * devList, 
                        const XStoreDeviceInfo * devElem, 
                        XStorePartitionInfo * newPartElem)
{
   listXStoreDeviceInfo * devListMove;
   listXStorePartitionInfo * newPartList;
   listXStorePartitionInfo * partListMove;

   DBUG_ENTER("listXStorePartitonInfo_insert_end");
   for (devListMove = devList ; 
         (devListMove != NULL) && (devListMove->deviceElem != devElem) ; 
         devListMove = devListMove->devNext)
   {
      /*do nothing*/
   }

   if (devListMove == NULL)
   {
      /* devElem does not exist */
      DBUG_RETURN(devList);
   }
   else
   {
      newPartList = (listXStorePartitionInfo *)STORAGE_MALLOC(sizeof(listXStorePartitionInfo));
      if (newPartList == NULL)
      {
         DBUG_PRINT("listXStorePartitonInfo_insert_end", ("malloc() failed. errno = %d",errno));
         DBUG_RETURN(NULL);
      }
      DBUG_PRINT_MEM("listXStorePartitonInfo_insert_end", newPartList);
      memset(newPartList, 0, sizeof(listXStorePartitionInfo));
      newPartList->partElem = newPartElem;
      newPartList->partNext = NULL;

      if (devListMove->listXStorePartitionInfoPerDevice == NULL)
      {
         devListMove->listXStorePartitionInfoPerDevice = newPartList;
      }
      else
      {
         for (partListMove = devListMove->listXStorePartitionInfoPerDevice ;
               partListMove->partNext != NULL ;
               partListMove = partListMove->partNext)
         {
            /*do nothing*/
         }

         partListMove->partNext = newPartList;
      }
      DBUG_RETURN(devList);
   }
}

/**
 * @brief Return size of partition list of a device i.e return number of partitions of a device
 */
uint32_t listXStorePartitonInfo_getSize(listXStoreDeviceInfo * devList, const XStoreDeviceInfo * devElem)
{
   uint32_t n = 0U;
   listXStoreDeviceInfo * devListMove;
   listXStorePartitionInfo * partListMove;

   DBUG_ENTER("listXStorePartitonInfo_getSize");
   if ((devElem != NULL) && (devList != NULL))
   {
      for (devListMove = devList ; 
            (devListMove != NULL) && (devListMove->deviceElem != devElem) ; 
            devListMove = devListMove->devNext)
      {
         /*do nothing*/
      }

      if ((devListMove != NULL) && (devListMove->listXStorePartitionInfoPerDevice != NULL))
      {
         n = 1U;
         for (partListMove = devListMove->listXStorePartitionInfoPerDevice ; 
               partListMove->partNext != NULL ; 
               (partListMove = partListMove->partNext ) )
         {
            n++;
            /*do nothing*/
         }

      }
   }
   DBUG_RETURN(n);
}

/**
 * @brief Get partition info present in gloabl device list by partition number
 */
XStorePartitionInfo * listXStorePartitionInfo_findElemByNum(listXStoreDeviceInfo * devList, 
                      const XStoreDeviceInfo * devElem, 
                      uint32_t partNum)
{
   uint32_t iter = 0U;
   listXStoreDeviceInfo * devListMove;
   listXStorePartitionInfo * partListTmp;

   DBUG_ENTER("listXStorePartitionInfo_findElemByNum");
   if ((devElem != NULL) && (devList != NULL))
   {
      for (devListMove = devList ; 
            (devListMove != NULL) && (devListMove->deviceElem != devElem) ; 
            devListMove = devListMove->devNext)
      {
         /*do nothing*/
      }

      if ((devListMove != NULL) && (devListMove->listXStorePartitionInfoPerDevice != NULL))
      {
         partListTmp = devListMove->listXStorePartitionInfoPerDevice;
         while (partListTmp != NULL)
         {
            if (iter == partNum)
            {
               DBUG_RETURN (partListTmp->partElem);
            }
            partListTmp = partListTmp->partNext;
            iter++;
         }
      }
   }
   DBUG_RETURN (NULL);
}

/**
 * @brief Search by partition name in global device list to return corresponding XStorePartitionInfo.
 */
XStorePartitionInfo * listXStorePartitionInfo_findElemByPartitionName(listXStoreDeviceInfo * devList, 
						  const XStoreDeviceInfo * devElem, 
						  const char * partition_name)
{
   listXStoreDeviceInfo * devListMove;
   listXStorePartitionInfo * partListTmp;

   DBUG_ENTER("listXStorePartitionInfo_findElemByNum");
   if ((devElem != NULL) && (devList != NULL))
   {
	  for (devListMove = devList ; 
			(devListMove != NULL) && (devListMove->deviceElem != devElem) ; 
			devListMove = devListMove->devNext)
	  {
		 /*do nothing*/
	  }

	  if ((devListMove != NULL) && (devListMove->listXStorePartitionInfoPerDevice != NULL))
	  {
		 partListTmp = devListMove->listXStorePartitionInfoPerDevice;
		 while (partListTmp != NULL)
		 {
		 	if(partListTmp->partElem)
	 		{
	 			if(0 == strncmp(partListTmp->partElem->device.name, partition_name,partListTmp->partElem->device.length))
 				{
				   DBUG_RETURN (partListTmp->partElem); 				
 				}
	 		}
			partListTmp = partListTmp->partNext;
		 }
	  }
   }
   DBUG_RETURN (NULL);
}


/**
 * @brief Delete partition info from gloabl device list
 */
listXStoreDeviceInfo * listXStorePartitonInfo_delete(listXStoreDeviceInfo * devList, 
                       const XStoreDeviceInfo * devElem)
{
   listXStoreDeviceInfo * devListMove;
   listXStorePartitionInfo * partListMove;
   listXStorePartitionInfo * partListTmp;
   uint32_t iter;

   DBUG_ENTER("listXStorePartitonInfo_delete");
   for (devListMove = devList ; 
         (devListMove != NULL) && (devListMove->deviceElem != devElem) ; 
         devListMove = devListMove->devNext)
   {
      /*do nothing*/
   }

   if (devListMove == NULL)
   {
      /* devElem does not exist */
      DBUG_RETURN(devList);
   }
   else
   {
      /* free also the memory for listXStorePartitionInfoPerDevice */
      partListMove = devListMove->listXStorePartitionInfoPerDevice;
      while (partListMove != NULL)
      {
         partListTmp = partListMove->partNext;
         STORAGE_FREE(partListMove->partElem->device.name);
         STORAGE_FREE(partListMove->partElem);
         STORAGE_FREE(partListMove);
         partListMove = partListTmp;
      }
      devListMove->listXStorePartitionInfoPerDevice = NULL;

      /* free also the memory for storageDiskInfoPerDevice */
      if (devListMove->storageDiskInfoPerDevice != NULL)
      {
         for (iter = 3U; iter < (uint32_t)MAX_PARTITIONS ; iter++)
         {
            if (devListMove->storageDiskInfoPerDevice->diskBuffer[iter] != NULL)
            {
               STORAGE_FREE(devListMove->storageDiskInfoPerDevice->diskBuffer[iter]);
            }
         }
         STORAGE_FREE(devListMove->storageDiskInfoPerDevice);
         devListMove->storageDiskInfoPerDevice = NULL;
      }

      DBUG_RETURN(devList);
   }    
}

/**
 * @brief Insert newDiskInfoElem into sessionList and get newSessionId
 */
listXStorePartitionSessionId * listXStorePartitionSessionId_insert_elem(
      listXStorePartitionSessionId * sessionList,
      storageDiskInfo * newDiskInfoElem)
{
   /* insert newDiskInfoElem into sessionList and get newSessionId */
   listXStorePartitionSessionId * newSessionList;
   listXStorePartitionSessionId * sessionlistMove;
   listXStorePartitionSessionId * sessionlistMovePrev = NULL;
   uint32_t iter = 0U;

   DBUG_ENTER("listXStorePartitionSessionId_insert_elem");

   /*prepare the new list element*/
   newSessionList = (listXStorePartitionSessionId *)STORAGE_MALLOC(sizeof(listXStorePartitionSessionId));
   if (newSessionList == NULL)
   {
      DBUG_PRINT("listXStorePartitionSessionId_insert_elem", ("malloc() failed"));
      DBUG_RETURN (NULL);
   }
   DBUG_PRINT_MEM("listXStorePartitionSessionId_insert_elem", newSessionList);
   memset(newSessionList, 0, sizeof(listXStorePartitionSessionId));
   newSessionList->storageDiskInfoPerSession = newDiskInfoElem;
   newSessionList->sessionNext = NULL;

   
   if (sessionList == NULL)   /*if list is empty, return sessionID as 0*/
   {
      newSessionList->sessionId = 0U;
      DBUG_RETURN (newSessionList);
   }
   else
   {
      for (sessionlistMove = sessionList ;    \
            ( (sessionlistMove->sessionId == iter) && (sessionlistMove->sessionNext != NULL) ) ;  \
             (sessionlistMove = sessionlistMove->sessionNext) )
      {
         sessionlistMovePrev = sessionlistMove;
		 iter++;
      }

      if (sessionlistMovePrev == NULL) /*previous for loop didn't run through even once.*/
      {
         if (sessionlistMove->sessionId != iter) /*for loop condition failed because of this*/
         {
            /* No element before */
            newSessionList->sessionNext = sessionlistMove; /*mean session id 0 is missing,add new element as 0 (first) list element*/
            newSessionList->sessionId = 0U;
            DBUG_RETURN (newSessionList);
         }
         else
         {
            /* Only one element, sessionId = 0, insert after this element */
            /* sessionlistMove == sessionList && sessionlistMove->sessionNext == NULL */
            sessionlistMove->sessionNext = newSessionList;
            newSessionList->sessionNext = NULL;
            newSessionList->sessionId = 1U;
         }
      }
      else
      {
         if (sessionlistMove->sessionId != iter)   /*for loop condition failed because of this*/
         {
            /* insert element at "iter" position, before the current position */
            newSessionList->sessionNext = sessionlistMove;
            sessionlistMovePrev->sessionNext = newSessionList;
            newSessionList->sessionId = iter;
         }
         else
         {
            /* insert at last position */
            /* sessionlistMove->sessionNext == NULL */
            sessionlistMove->sessionNext = newSessionList;
            newSessionList->sessionNext = NULL;
            newSessionList->sessionId = iter + 1U;
         }
      }
   }
   /* The first element have not changed */
   DBUG_RETURN (sessionList);
}

/**
 * @brief Get storageDiskInfo from sessionList by searching with sessionId
 */
storageDiskInfo * listXStorePartitionSessionId_findElemByNum(listXStorePartitionSessionId * sessionList, 
                  XStorePartitionSessionId sessionId)
{
   listXStorePartitionSessionId * listSessionTmp = sessionList;

   DBUG_ENTER("listXStorePartitionSessionId_findElemByNum");
   while (listSessionTmp != NULL)
   {
      if (listSessionTmp->sessionId == sessionId)
      {
         DBUG_RETURN (listSessionTmp->storageDiskInfoPerSession);
      }
      listSessionTmp = listSessionTmp->sessionNext;
   }
   DBUG_RETURN (NULL);
}

/**
 * @brief Remove session from sessionList. 
 */
listXStorePartitionSessionId * listXStorePartitionSessionId_remove_elem(
      listXStorePartitionSessionId * sessionList,
      const storageDiskInfo * removeDiskInfoElem)
{
   listXStorePartitionSessionId * sessionlistMove;
   listXStorePartitionSessionId * sessionlistMovePrev;
   listXStorePartitionSessionId * sessionlistTmp;
   uint32_t iter;

   DBUG_ENTER("listXStorePartitionSessionId_remove_elem");
   sessionlistMovePrev = NULL;
   for (sessionlistMove = sessionList ;    \
         (sessionlistMove != NULL) && (sessionlistMove->storageDiskInfoPerSession != removeDiskInfoElem) ;  \
		 ( sessionlistMove = sessionlistMove->sessionNext ))
   {
	   sessionlistMovePrev = sessionlistMove;
   }

   if (sessionlistMove == NULL)
   {
      /* Element to remove does not exist */
      DBUG_RETURN (sessionList);
   }
   else
   {
      if (sessionlistMovePrev == NULL)
      {
         /* No element before */
         /* Keep the next element */
         sessionlistTmp = sessionlistMove->sessionNext;
         /* free the memory */
         if (sessionlistMove->storageDiskInfoPerSession != NULL)
         {
            for (iter = 3U ; iter < (uint32_t)MAX_PARTITIONS ; iter++)
            {
               if (sessionlistMove->storageDiskInfoPerSession->diskBuffer[iter] != NULL)
               {
                  STORAGE_FREE(sessionlistMove->storageDiskInfoPerSession->diskBuffer[iter]);
               }
            }
            STORAGE_FREE(sessionlistMove->storageDiskInfoPerSession);
         }
         STORAGE_FREE(sessionlistMove);
         /* Next element becomes the first */
         DBUG_RETURN (sessionlistTmp);
      }
      else
      {
         /* remove the element found */
         sessionlistMovePrev->sessionNext = sessionlistMove->sessionNext;
         /* free the memory */
         if (sessionlistMove->storageDiskInfoPerSession != NULL)
         {
            for (iter = 3U ; iter < (uint32_t)MAX_PARTITIONS ; iter++)
            {
               if (sessionlistMove->storageDiskInfoPerSession->diskBuffer[iter] != NULL)
               {
                  STORAGE_FREE(sessionlistMove->storageDiskInfoPerSession->diskBuffer[iter]);
               }
            }
            STORAGE_FREE(sessionlistMove->storageDiskInfoPerSession);
         }
         STORAGE_FREE(sessionlistMove);
         /* First element have not changed */
         DBUG_RETURN (sessionList);
      }
   }
}

/**
 * @brief Remove session list.
 */
void listXStorePartitionSessionId_delete(listXStorePartitionSessionId * sessionList)
{
   DBUG_ENTER("listXStorePartitionSessionId_delete");
   while (sessionList != NULL)
   {
      sessionList = listXStorePartitionSessionId_remove_elem(sessionList, sessionList->storageDiskInfoPerSession);
   }
   DBUG_VOID_RETURN;
}

/**
 * @brief Display Device information
 */

void Display_XStoreDeviceInfo(const XStoreDeviceInfo * XStoreDeviceInfo_disp)
{
#if defined (_STORAGE_HELPER_DEBUG)
   if (XStoreDeviceInfo_disp != NULL)
   {
      DBUG_PRINT("Display_XStoreDeviceInfo",("\n"));
      DBUG_PRINT("Display_XStoreDeviceInfo",("  \t sectorCount   =")); STORAGE_PRINTF_INT64(XStoreDeviceInfo_disp->sectorCount);
      DBUG_PRINT("Display_XStoreDeviceInfo",("  \t device.name   = %s\n", XStoreDeviceInfo_disp->device.name));
      DBUG_PRINT("Display_XStoreDeviceInfo",("  \t device.length = %lu\n", XStoreDeviceInfo_disp->device.length));
      DBUG_PRINT("Display_XStoreDeviceInfo",("  \t sectorSize    = %lu\n", XStoreDeviceInfo_disp->sectorSize));
      DBUG_PRINT("Display_XStoreDeviceInfo",("  \t deviceType    = %lu\n", XStoreDeviceInfo_disp->deviceType));
#if defined (_STORAGE_LINUX)      
      DBUG_PRINT("Display_XStoreDeviceInfo",("  \t features      = 0x%x\n", (uint32_t)XStoreDeviceInfo_disp->features));
#else
      DBUG_PRINT("Display_XStoreDeviceInfo",("  \t features      = %lu\n", (uint32_t)XStoreDeviceInfo_disp->features));
#endif
      DBUG_PRINT("Display_XStoreDeviceInfo",("  \t powerState    = %lu\n", XStoreDeviceInfo_disp->powerState));
      DBUG_PRINT("Display_XStoreDeviceInfo",("\n"));
   }
#endif 
}

/**
 * @brief Display Partition information of a partition.
 */
void Display_XStorePartitionInfo(const XStorePartitionInfo * XStorePartitionInfo_disp)
{
#if defined (_STORAGE_HELPER_DEBUG)
   if (XStorePartitionInfo_disp != NULL)
   {
      DBUG_PRINT("Display_XStorePartitionInfo",("\n"));
      DBUG_PRINT("Display_XStorePartitionInfo",("  \t startSector   =")); STORAGE_PRINTF_INT64(XStorePartitionInfo_disp->startSector);
      DBUG_PRINT("Display_XStorePartitionInfo",("  \t numSectors    =")); STORAGE_PRINTF_INT64(XStorePartitionInfo_disp->numSectors);
      DBUG_PRINT("Display_XStorePartitionInfo",("  \t device.name   = %s\n", XStorePartitionInfo_disp->device.name));
      DBUG_PRINT("Display_XStorePartitionInfo",("  \t device.length = %lu\n", XStorePartitionInfo_disp->device.length));
#if defined (_STORAGE_LINUX)      
      DBUG_PRINT("Display_XStorePartitionInfo",("  \t features      = 0x%x\n",(uint32_t) XStorePartitionInfo_disp->features));
#else
      DBUG_PRINT("Display_XStorePartitionInfo",("  \t features      = %lu\n",(uint32_t) XStorePartitionInfo_disp->features));
#endif

      DBUG_PRINT("Display_XStorePartitionInfo",("  \t type          = %d\n", XStorePartitionInfo_disp->type));
      DBUG_PRINT("Display_XStorePartitionInfo",("\n"));
   }
#endif
}


