/**
 * @file    storage_power.c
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
#include <errno.h>
#include <unistd.h>

/* private include */
#include <storage_priv.h>

#define ATA_STATUS_REGVAL_SUCCESS   (0x50U)
#define ATA_CHKPWR_REGVAL_STANDBY   (0x00U)
#define ATA_CHKPWR_REGVAL_IDLE      (0x80U)
#define ATA_CHKPWR_REGVAL_ACTIVE    (0xffU)
#define ATA_CHKPWR_REGVAL_PM0ACTIVE_SPINDOWN    (0x40U)
#define ATA_CHKPWR_REGVAL_PM0ACTIVE_SPINUP      (0x41U)

/*****************************************************************************/
/*** E X T E R N *************************************************************/ 
/*****************************************************************************/
extern listXStoreDeviceInfo * myListXStoreDeviceInfo;
extern int32_t g_storageHelperApiInit;
extern pthread_mutex_t * g_storageGlobalMutexLock ;

/*****************************************************************************/
/*** S T A T I C *************************************************************/ 
/*****************************************************************************/

/*****************************************************************************/
/*** P U B L I C  I N T E R F A C E ******************************************/ 
/*****************************************************************************/
/**
 ******************************************************************
 *
 * @brief Puts the specified device into the specified power state.
 * It internally issues ATA power mangement commands through SCSI 
 * command ATA Passthrough(16). 
 *
 * @param[in] device
 * @param[in] powerState
 *
 * @see storage_drive_taskfile()
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_power_control(const DeviceName * const device, const uint32_t powerState)
{
   XStoreDeviceInfo * pXStoreDeviceInfo = NULL;
   XStoreATADeviceCommand * pXStoreATADeviceCommand = NULL;
   XStoreATAInRegisters * pXStoreATAInRegisters = NULL;
   XStoreATAOutRegisters * pXStoreATAOutRegisters = NULL;
   int32_t ret;
   uint8_t                 ui8Status = 0U; 

   DBUG_ENTER("xstore_power_control");
   do 
   {

      if (g_storageHelperApiInit != 1)
      {
         DBUG_PRINT("xstore_power_control", ("Storage Helper API has not been initialised"));
         DBUG_RETURN(-1);
      }

      if ((device == NULL) || \
            ((powerState < XSTORE_POWER_NORMAL) || (powerState > XSTORE_POWER_SLEEP)))
      {
         DBUG_PRINT("xstore_power_control", ("invalid parameter"));
         errno = EINVAL;
         DBUG_RETURN(-1);
      }

      ret = storage_mutex_lock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

      pXStoreDeviceInfo = listXStoreDeviceInfo_findElemByName(myListXStoreDeviceInfo, *device);
      if (pXStoreDeviceInfo == NULL)
      {
         DBUG_PRINT("xstore_power_control", ("no such device"));
         errno = ENODEV;
         ui8Status = 1U;
         break;
      }

      if (powerState != XSTORE_POWER_NORMAL ) 
      {
         if ((powerState & pXStoreDeviceInfo->features) == 0U)
         {
            DBUG_PRINT("xstore_power_control", ("this feature is not supported"));
            errno = EIO;
            ui8Status = 1U;
            break;
         }
      }

      switch (pXStoreDeviceInfo->features & XSTORE_DEVICE_FEATURE_ATA_PASSTHROUGH)
      {
         case XSTORE_DEVICE_FEATURE_ATA_PASSTHROUGH:
            {
               pXStoreATADeviceCommand = (XStoreATADeviceCommand *)STORAGE_MALLOC(sizeof(XStoreATADeviceCommand));
               if (pXStoreATADeviceCommand == NULL)
               {
                  DBUG_PRINT("xstore_power_control()", ("malloc() failed, errno = %d", errno));
                  ui8Status = 1U;
                  break;
               }
               DBUG_PRINT_MEM("xstore_power_control()", pXStoreATADeviceCommand);

               pXStoreATAInRegisters = (XStoreATAInRegisters *)STORAGE_MALLOC(sizeof(XStoreATAInRegisters));
               if (pXStoreATAInRegisters == NULL)
               {
                  DBUG_PRINT("xstore_power_control()", ("malloc() failed, errno = %d", errno));
                  ui8Status = 1U;
                  break;
               }
               DBUG_PRINT_MEM("xstore_power_control()", pXStoreATAInRegisters);

               pXStoreATAOutRegisters = (XStoreATAOutRegisters *)STORAGE_MALLOC(sizeof(XStoreATAOutRegisters));
               if (pXStoreATAOutRegisters == NULL)
               {
                  DBUG_PRINT("xstore_power_control()", ("malloc() failed, errno = %d", errno));
                  ui8Status = 1U;
                  break;
               }
               DBUG_PRINT_MEM("xstore_power_control()", pXStoreATAOutRegisters);

               memset(pXStoreATADeviceCommand, 0, sizeof(XStoreATADeviceCommand));
               memset(pXStoreATAInRegisters, 0, sizeof(XStoreATAInRegisters));
               memset(pXStoreATAOutRegisters, 0, sizeof(XStoreATAOutRegisters));
               pXStoreATADeviceCommand->inAtaRegs = pXStoreATAInRegisters;
               pXStoreATADeviceCommand->outAtaRegs = pXStoreATAOutRegisters;
               switch (powerState)
               {
                  case XSTORE_POWER_NORMAL:
                     {
                        if (pXStoreDeviceInfo->powerState == XSTORE_POWER_SLEEP)  
                        {
                           pXStoreATAInRegisters->commandReg = XSTORE_ATA_DEVICE_RESET;
                           DBUG_PRINT("xstore_power_control", \
                                 ("INFO##  POWER_NORMAL - DEVICE RESET   ## PREV power state:[%lu]", \
                                  pXStoreDeviceInfo->powerState ));                         
                        }
                        else
                        {
                           pXStoreATAInRegisters->commandReg = XSTORE_ATA_IDLE_IMMEDIATE;
                           DBUG_PRINT("xstore_power_control", \
                                 ("INFO## POWER_NORMAL - IDLE IMMEDIATE ## PREV power state:[%lu]", \
                                  pXStoreDeviceInfo->powerState ));                       
                        }

                        break;
                     }
                  case XSTORE_POWER_IDLE:
                     {
                        pXStoreATAInRegisters->commandReg = XSTORE_ATA_IDLE_IMMEDIATE;
						#if defined (_STORAGE_LINUX)
							sync(); /*581103 and 581419 - Storage helper to call sync before disk standby*/	
						#endif
                        DBUG_PRINT("xstore_power_control", ("INFO##  POWER_IDLE"));
                        break;
                     }
                  case XSTORE_POWER_STANDBY:
                     {
                        pXStoreATAInRegisters->commandReg = XSTORE_ATA_STANDBY_IMMEDIATE;
						#if defined (_STORAGE_LINUX)
						  sync(); /*581103 and 581419 - Storage helper to call sync before disk standby*/	
						#endif
                        DBUG_PRINT("xstore_power_control", ("INFO##  POWER_STANDBY"));
                        break;
                     }
                  case XSTORE_POWER_SLEEP:
                     {
                        pXStoreATAInRegisters->commandReg = XSTORE_ATA_SLEEP;
						#if defined (_STORAGE_LINUX)
							sync(); /*581103 and 581419 - Storage helper to call sync before disk standby*/	
						#endif
                        DBUG_PRINT("xstore_power_control", ("INFO##  POWER_SLEEP"));
                        break;
                     }
                     /* no default case, error case tests have been performed before */
                  default:
                     {

                     }
               }
               if ( ui8Status )
               {
                  break;
               }

#if defined (_STORAGE_LINUX_STB)
               ret = storage_drive_taskfile(pXStoreDeviceInfo, pXStoreATADeviceCommand);
               if (ret != 0)
               {
                  DBUG_PRINT("xstore_power_control", ("storage_drive_taskfile() failed"));
                  ui8Status = 1U;
                  break;
               }
#endif
               /* Update the XStoreDeviceInfo powerState paramater of listXStoreDeviceInfo */
               pXStoreDeviceInfo->powerState = powerState;
               break;
            }
         default:
            {
               DBUG_PRINT("xstore_power_control", ("Unable to perform the command"));
               errno = EINVAL;
               ui8Status = 1U;
               break;
            }
      }
      if ( ui8Status )
      {
         break;
      }

      STORAGE_FREE(pXStoreATADeviceCommand);
      STORAGE_FREE(pXStoreATAInRegisters);
      STORAGE_FREE(pXStoreATAOutRegisters);
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

   }while(0);

   if ( ui8Status )   
   {
      if (pXStoreATADeviceCommand != NULL) {STORAGE_FREE(pXStoreATADeviceCommand);}
      if (pXStoreATAInRegisters != NULL) {STORAGE_FREE(pXStoreATAInRegisters);}
      if (pXStoreATAOutRegisters != NULL) {STORAGE_FREE(pXStoreATAOutRegisters);}
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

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
 * @brief Get the current power state of the specified device
 * It internally uses ATA command(Check power mode 0xE5h). 
 *
 * @param[in] device
 * @param[out] powerState
 *
 * @see storage_drive_taskfile()
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_get_power_state(const DeviceName * const device, uint32_t * const  powerState)
{
   XStoreDeviceInfo * pXStoreDeviceInfo = NULL;
   XStoreATADeviceCommand * pXStoreATADeviceCommand = NULL;
   XStoreATAInRegisters * pXStoreATAInRegisters = NULL;
   XStoreATAOutRegisters * pXStoreATAOutRegisters = NULL;
   int32_t ret;
   uint8_t                 ui8Status = 0U; 

   DBUG_ENTER("xstore_get_power_state");
   do 
   {
      if (g_storageHelperApiInit != 1)
      {
         DBUG_PRINT("xstore_get_power_state", ("Storage Helper API has not been initialised"));
         DBUG_RETURN(-1);
      }

      if ((device == NULL) || (powerState == NULL))
      {
         DBUG_PRINT("xstore_get_power_state", ("invalid parameter"));
         errno = EINVAL;
         DBUG_RETURN(-1);
      }

      ret = storage_mutex_lock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */

      pXStoreDeviceInfo = listXStoreDeviceInfo_findElemByName(myListXStoreDeviceInfo, *device);
      if (pXStoreDeviceInfo == NULL)
      {
         DBUG_PRINT("xstore_get_power_state", ("no such device"));
         errno = ENODEV;
         ui8Status = 1U;
         break;
      }

      switch (pXStoreDeviceInfo->features & XSTORE_DEVICE_FEATURE_ATA_PASSTHROUGH)
      {
         case XSTORE_DEVICE_FEATURE_ATA_PASSTHROUGH:
            {
               pXStoreATADeviceCommand = (XStoreATADeviceCommand *)STORAGE_MALLOC(sizeof(XStoreATADeviceCommand));
               if (pXStoreATADeviceCommand == NULL)
               {
                  DBUG_PRINT("xstore_get_power_state()", ("malloc() failed, errno = %d", errno));
                  ui8Status = 1U;
                  break;
               }
               DBUG_PRINT_MEM("xstore_get_power_state()", pXStoreATADeviceCommand);

               pXStoreATAInRegisters = (XStoreATAInRegisters *)STORAGE_MALLOC(sizeof(XStoreATAInRegisters));
               if (pXStoreATAInRegisters == NULL)
               {
                  DBUG_PRINT("xstore_get_power_state()", ("malloc() failed, errno = %d", errno));
                  ui8Status = 1U;
                  break;
               }
               DBUG_PRINT_MEM("xstore_get_power_state()", pXStoreATAInRegisters);

               pXStoreATAOutRegisters = (XStoreATAOutRegisters *)STORAGE_MALLOC(sizeof(XStoreATAOutRegisters));
               if (pXStoreATAOutRegisters == NULL)
               {
                  DBUG_PRINT("xstore_get_power_state()", ("malloc() failed, errno = %d", errno));
                  ui8Status = 1U;
                  break;
               }
               DBUG_PRINT_MEM("xstore_get_power_state()", pXStoreATAOutRegisters);

               memset(pXStoreATADeviceCommand, 0, sizeof(XStoreATADeviceCommand));
               memset(pXStoreATAInRegisters, 0, sizeof(XStoreATAInRegisters));
               memset(pXStoreATAOutRegisters, 0, sizeof(XStoreATAOutRegisters));
               pXStoreATADeviceCommand->inAtaRegs = pXStoreATAInRegisters;
               pXStoreATADeviceCommand->outAtaRegs = pXStoreATAOutRegisters;

               pXStoreATAInRegisters->commandReg = XSTORE_ATA_CHECK_POWER;
#if defined (_STORAGE_LINUX_STB)
               ret = storage_drive_taskfile(pXStoreDeviceInfo, pXStoreATADeviceCommand);
               if (ret != 0)
               {
                  DBUG_PRINT("xstore_get_power_state", ("storage_drive_taskfile() failed"));
                  ui8Status = 1U;
                  break;
               }
#endif
               if(pXStoreATAOutRegisters->statusReg == ATA_STATUS_REGVAL_SUCCESS)
               {
                  switch(pXStoreATAOutRegisters->sectorCountReg)
                  {
                     case ATA_CHKPWR_REGVAL_STANDBY:
                        *powerState = XSTORE_POWER_STANDBY;
                        break;
                     case ATA_CHKPWR_REGVAL_IDLE:
                        *powerState = XSTORE_POWER_IDLE;
                        break;
                     case ATA_CHKPWR_REGVAL_ACTIVE:
                     case ATA_CHKPWR_REGVAL_PM0ACTIVE_SPINUP:
                     case ATA_CHKPWR_REGVAL_PM0ACTIVE_SPINDOWN:            
                        *powerState = XSTORE_POWER_NORMAL;
                        break;
                     default:
                        DBUG_PRINT("xstore_get_power_state", ("Invalid power state (%d) from ATA output register.",
                                 pXStoreATAOutRegisters->sectorCountReg));
                        errno = EIO;
                        ui8Status = 1U;
                  }
               }
               else
               {
                  DBUG_PRINT("xstore_get_power_state", ("ATA (output Registers) Returned failed status(%d).",
                           pXStoreATAOutRegisters->statusReg));
                  errno = EIO;
                  ui8Status = 1U;
                  break;         
               }
               /* Update the XStoreDeviceInfo powerState paramater of listXStoreDeviceInfo */
               pXStoreDeviceInfo->powerState = *powerState;
               break;
            }
         default:
            {
               DBUG_PRINT("xstore_get_power_state", ("ATA passthrough is not enabled in Device features field."));
               errno = EIO;
               ui8Status = 1U;
               break;
            }
      }
      if ( ui8Status )
      {
         break;
      }


   }while(0);

   if (pXStoreATADeviceCommand != NULL) {STORAGE_FREE(pXStoreATADeviceCommand);}
   if (pXStoreATAInRegisters != NULL) {STORAGE_FREE(pXStoreATAInRegisters);}
   if (pXStoreATAOutRegisters != NULL) {STORAGE_FREE(pXStoreATAOutRegisters);}
   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
   ret = ret; /*Avoid MISARA Warning */

   if ( ui8Status )   
   {
      DBUG_RETURN(-1);
   }
   else
   {
      DBUG_RETURN(0);
   }     
}

