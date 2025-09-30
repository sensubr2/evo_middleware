/**
 * @file    storage_passthrough.c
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
#include <unistd.h>
#include <stropts.h>
#include <errno.h>
#if defined (_STORAGE_LINUX)
#include <scsi/sg.h>
#endif 
#if defined (_STORAGE_LINUX_STB)
#include <sys/mount.h> /* for BLKRRPART */
#endif
#ifdef __mips__
#include <sys/cachectl.h>
#include <asm/cachectl.h>
#endif

/* private include */
#include <storage_priv.h>

/*****************************************************************************/
/*** E X T E R N *************************************************************/ 
/*****************************************************************************/
extern listXStoreDeviceInfo * myListXStoreDeviceInfo;
extern int32_t g_storageHelperApiInit;
extern pthread_mutex_t * g_storageGlobalMutexLock ;


#ifdef _STORAGE_LINUX_STB
static int32_t storage_ReadWriteSector(const XStoreDeviceInfo * pXStoreDeviceInfo,
      const XStoreATADeviceCommand * pXStoreATADeviceCommand);
#endif


/*****************************************************************************/
/*** S T A T I C *************************************************************/ 
/*****************************************************************************/
#if defined (_STORAGE_HELPER_DEBUG) && defined (_STORAGE_LINUX_STB)
static void dumpBuf(const unsigned char *buffer, size_t length)
{
   uint32_t iter, line = 0U;
   unsigned char strLine[81], *ptr = strLine;

   DBUG_ENTER("dumpBuf");

   strLine[80] = (unsigned char)'\0';
   for (iter = 0U; iter < length; iter++)
   {
      sprintf((char *)ptr, "0x%02x ", buffer[iter]);
      ptr += 5;
      line++;
      if ((line >= 16U) || (iter == (length - 1U)))
      {
         DBUG_PRINT("dumpBuf",("%s", strLine));
         line = 0U;
         ptr = strLine;
      }
   }
   DBUG_PRINT("dumpBuf", (""));
   DBUG_VOID_RETURN;
}
#endif /*_STORAGE_HELPER_DEBUG && _STORAGE_LINUX_STB*/
/*****************************************************************************/
/*** P U B L I C  I N T E R F A C E ******************************************/ 
/*****************************************************************************/

/**
 ******************************************************************
 *
 * @brief This is called when client calls ATA Read/Write Sector command.
 * It reads/writes sectors to/from the specified device. Instead of calling ATA
 * read/write secotrs commands, we are using read/write system calls in storage helper.
 *
 * @param[in] pXStoreDeviceInfo - Device info
 * @param[out] pXStoreATADeviceCommand - which contain ata coomand and read/write
 * buffer
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
#ifdef _STORAGE_LINUX_STB
static int32_t storage_ReadWriteSector(const XStoreDeviceInfo * pXStoreDeviceInfo,
      const XStoreATADeviceCommand * pXStoreATADeviceCommand)
{
   int32_t                    ret;
   int32_t                    fd = -1;   
#if 0
   int32_t                    open_flags = (int32_t)( (uint32_t)O_RDWR|(uint32_t)O_NONBLOCK);
#else
   int32_t                    open_flags;
#endif
   size_t                     bufferSize = 0U;
   size_t                     bufferSizeForCurrentTransfer = 0U;   
   size_t                     bufferSizeRemaining = 0U;   
   size_t                     bufferSizeCompleted = 0U;   
   size_t                     SectorCountForCurrentTransfer = 0U;  
   size_t                     SectorCountRemaining = 0U;  
   size_t                     SectorCountCompleted = 0U;  
   uint8_t                 ata_protocol = 0U;
   char                    *pcbuffer = NULL;
   char                                           *pcAllocatedBuffer=NULL;    
   uint8_t                 bIsExtended = 0U; 
   uint32_t                   SectorStart = 0U;  
   uint8_t                 ui8Status = 0U; 
   uint32_t                      ui32Flags = 0U;

   DBUG_ENTER("storage_ReadWriteSector");

   /* MISRA happy */
   ui32Flags = ((uint32_t)O_RDWR) | ((uint32_t)O_NONBLOCK);
   open_flags = (int32_t)ui32Flags;
   do
   {

      switch (pXStoreATADeviceCommand->inAtaRegs->commandReg)
      {

         case  XSTORE_ATA_WRITE_SECTOR:
            {
               ata_protocol = ATA_PROTOCOL_PO;
               bIsExtended = 0U;
               bufferSize = pXStoreATADeviceCommand->dataLength;
               if (pXStoreATADeviceCommand->inBuffer == NULL)
               {
                  DBUG_PRINT("storage_ReadWriteSector", ("Invalid XStoreATADeviceCommand inBuffer parameter"));
                  ui8Status = 1U;
                  break;
               }
               break;
            }
         case  XSTORE_ATA_READ_SECTOR:          
            {
               ata_protocol = ATA_PROTOCOL_PI;
               bIsExtended = 0U;
               bufferSize = pXStoreATADeviceCommand->dataLength;
               if (pXStoreATADeviceCommand->outBuffer == NULL)
               {
                  DBUG_PRINT("storage_ReadWriteSector", ("Invalid XStoreATADeviceCommand outBuffer parameter"));
                  ui8Status = 1U;
                  break;                    
               }
               break;
            }              
         default:
            {

               DBUG_PRINT("storage_ReadWriteSector", \
                     ("commandReg value 0x%x does not exist", pXStoreATADeviceCommand->inAtaRegs->commandReg));
               ui8Status = 1U;
               break;                    
            }
      }

      if ( ui8Status )
      {
         break;
      }

#if defined(__arm__) || defined(_STORAGE_PLATFORM_ARM)
         if (pXStoreATADeviceCommand->inAtaRegs->commandReg== XSTORE_ATA_WRITE_SECTOR)
#else
      if (pXStoreATADeviceCommand->inAtaRegs->commandReg== XSTORE_ATA_WRITE_SECTOR ||
            pXStoreATADeviceCommand->inAtaRegs->commandReg== XSTORE_ATA_READ_SECTOR)
#endif
         {
#if 0 /* MISRA testing */             
            open_flags |= O_DIRECT;
#else
            /* for MISRA */
            ui32Flags = ((uint32_t) open_flags) | ((uint32_t)O_DIRECT);
            open_flags = (int32_t)ui32Flags;
#endif
         }

      DBUG_PRINT("storage_ReadWriteSector", ("pXStoreDeviceInfo->device.name = (%s) open_flags = 0x%x ", \
               pXStoreDeviceInfo->device.name,open_flags));

      fd = open(pXStoreDeviceInfo->device.name, open_flags);
      if (fd < 0)
      {
         if (get_errno() == EROFS)
         {
            ui32Flags = ((uint32_t)open_flags) & (~((uint32_t)O_WRONLY));
            open_flags = (int32_t)ui32Flags ;

#if defined(__arm__) || defined(_STORAGE_PLATFORM_ARM)
               if (pXStoreATADeviceCommand->inAtaRegs->commandReg== XSTORE_ATA_WRITE_SECTOR)
#else
            if (pXStoreATADeviceCommand->inAtaRegs->commandReg== XSTORE_ATA_WRITE_SECTOR ||
                  pXStoreATADeviceCommand->inAtaRegs->commandReg== XSTORE_ATA_READ_SECTOR)
#endif
               {
#if 0
                    open_flags |= O_DIRECT;
#else

                    /* for MISRA */
                    ui32Flags = ((uint32_t) open_flags) | ((uint32_t)O_DIRECT);
                    open_flags = (int32_t)ui32Flags;
#endif
               }
            DBUG_PRINT("storage_ReadWriteSector", \
                  ("pXStoreDeviceInfo->device.name = (%s) open_flags = 0x%x ", pXStoreDeviceInfo->device.name,open_flags));
            fd = open (pXStoreDeviceInfo->device.name, open_flags);
            if (fd < 0)
            {
               DBUG_PRINT("storage_ReadWriteSector", \
                     ("open() failed for %s, errno = %d", pXStoreDeviceInfo->device.name, errno));
               ui8Status = 1U;
               break;
            }
         }
         else
         {
            DBUG_PRINT("storage_ReadWriteSector", \
                  ("open() failed for %s, errno = %d", pXStoreDeviceInfo->device.name, errno));
            ui8Status = 1U;
            break;
         }
      }

      SectorCountRemaining = pXStoreATADeviceCommand ->inAtaRegs ->sectorCountReg;

      bufferSizeRemaining = pXStoreATADeviceCommand ->dataLength;

      if ( SectorCountRemaining == 0U )
      {
         if ( bIsExtended )
         {
            SectorCountRemaining  = 65536U;
         }
         else
         {
            SectorCountRemaining  = 256U;
         }
      }
      /* 28 bit Addressing*/
      SectorStart = 
         ( ( (uint32_t)pXStoreATADeviceCommand ->inAtaRegs ->devHeadReg & 0x0FU ) << 24 ) 
         | ( (uint32_t)pXStoreATADeviceCommand ->inAtaRegs ->cylHighReg << 16 ) 
         | ( (uint32_t)pXStoreATADeviceCommand ->inAtaRegs ->cylLowReg << 8 ) 
         | ( pXStoreATADeviceCommand ->inAtaRegs ->sectorNumberReg );

      DBUG_PRINT("storage_ReadWriteSector", ("ATAInRegisters registers :\n"                                   \
               "  commandReg      = 0x%x,\n  devControlReg   = 0x%x,\n"        \
               "  devHeadReg      = 0x%x,\n  cylHighReg      = 0x%x,\n"        \
               "  cylLowReg       = 0x%x,\n  featuresReg     = 0x%x,\n"        \
               "  sectorCountReg  = 0x%x,\n  sectorNumberReg = 0x%x\n",        \
               (uint8_t)pXStoreATADeviceCommand->inAtaRegs->commandReg, \
               (uint8_t)pXStoreATADeviceCommand->inAtaRegs->devControlReg,        \
               (uint8_t)pXStoreATADeviceCommand->inAtaRegs->devHeadReg,\
               (uint16_t) pXStoreATADeviceCommand->inAtaRegs->cylHighReg,           \
               (uint16_t)pXStoreATADeviceCommand->inAtaRegs->cylLowReg, \
               (uint16_t)pXStoreATADeviceCommand->inAtaRegs->featuresReg,           \
               (uint16_t)pXStoreATADeviceCommand->inAtaRegs->sectorCountReg, \
               (uint16_t)pXStoreATADeviceCommand->inAtaRegs->sectorNumberReg));


      /* For testing the taskfile for 48 bti addressing */
      while ( SectorCountRemaining  && (!ui8Status))
      {
         if ( SectorCountRemaining > STORAGE_BLOCK_SIZE )
         {
            SectorCountForCurrentTransfer = STORAGE_BLOCK_SIZE;
         }
         else
         {
            SectorCountForCurrentTransfer = SectorCountRemaining;
         }

         bufferSizeForCurrentTransfer = SectorCountForCurrentTransfer * (size_t)SECTOR_SIZE;

         if ( pcAllocatedBuffer  == NULL )
         {
            pcAllocatedBuffer = (char *)STORAGE_MALLOC( bufferSizeForCurrentTransfer + SECTOR_SIZE);
            if (pcAllocatedBuffer == NULL)
            {
               DBUG_PRINT("storage_disk_partitions_read", ("malloc() failed, errno = %d", errno));
               ui8Status = 1U;
               break;
            }
         }
         memset( pcAllocatedBuffer, 0x00, (bufferSizeForCurrentTransfer + SECTOR_SIZE));
         pcbuffer = pcAllocatedBuffer;
#if defined(__arm__) || defined(_STORAGE_PLATFORM_ARM)
         if (pXStoreATADeviceCommand->inAtaRegs->commandReg== XSTORE_ATA_WRITE_SECTOR)
            pcbuffer += (SECTOR_SIZE - ((unsigned long) pcbuffer % SECTOR_SIZE));
#else
         pcbuffer += (SECTOR_SIZE - ((unsigned long) pcbuffer % SECTOR_SIZE));
#endif

         ret = lseek(fd, ( ( (off_t)SectorStart  + (off_t)SectorCountCompleted ) * SECTOR_SIZE ), SEEK_SET);

         DBUG_PRINT("storage_ReadWriteSector", ("dataLength = %d \n"                                   \
                  "  SectorCountRemaining      = %d,\n  bufferSizeRemaining   = %d,\n"        \
                  "  SectorStart      = 0x%x,\n  SectorCountForCurrentTransfer      = %d,\n"        \
                  "  bufferSizeForCurrentTransfer       = %d,\n  SectorCountCompleted     = %d,\n"        \
                  "  offset  = 0x%x\n ",        \
                  pXStoreATADeviceCommand ->dataLength, SectorCountRemaining,        \
                  bufferSizeRemaining, SectorStart,           \
                  SectorCountForCurrentTransfer, bufferSizeForCurrentTransfer,           \
                  SectorCountCompleted, ( ( (off_t)SectorStart  + (off_t)SectorCountCompleted ) * SECTOR_SIZE )));

         if ( ( bufferSizeForCurrentTransfer != 0U ) && ( ata_protocol == ATA_PROTOCOL_PI ) )
         {
            DBUG_PRINT("storage_disk_partitions_read", ("read() bufferSizeForCurrentTransfer=%d, offset=%d",
                     bufferSizeForCurrentTransfer, ( (off_t)SectorStart  + (off_t)SectorCountCompleted ) * SECTOR_SIZE ));
            if (pXStoreATADeviceCommand->inAtaRegs->commandReg== XSTORE_ATA_READ_SECTOR)
            {
#ifdef __mips__
               ret =  cacheflush(pcbuffer, bufferSizeForCurrentTransfer,DCACHE);
               if(ret == -1)
               {
                  DBUG_PRINT("storage_ReadWriteSector", ("cacheflush() failed, errno = %d", errno));
               }
               else
               {
                  DBUG_PRINT("storage_ReadWriteSector", ("cacheflush() success."));
               }
#endif
            }

            ret = read( fd, pcbuffer, bufferSizeForCurrentTransfer );
            if ( (ret <0 ) || ( (size_t)ret != bufferSizeForCurrentTransfer ) )
            {
               DBUG_PRINT("storage_disk_partitions_read", ("read() failed, errno = %d, size=%d, offset=%d",
                        errno, bufferSizeForCurrentTransfer, 
                        ( (off_t)SectorStart  + (off_t)SectorCountCompleted ) * SECTOR_SIZE ));
               ui8Status = 1U;
               break;
            }
            else
            {
               DBUG_PRINT("storage_disk_partitions_read", \
                     ("read() success. pcbuffer[ %d ] = 0x%x pcbuffer[ %d ] = 0x%x ",
                      bufferSizeForCurrentTransfer-2, pcbuffer[bufferSizeForCurrentTransfer-2],
                      bufferSizeForCurrentTransfer-1, pcbuffer[bufferSizeForCurrentTransfer-1]));
            }
            memcpy( ( pXStoreATADeviceCommand->outBuffer + bufferSizeCompleted ), pcbuffer, bufferSizeForCurrentTransfer);
         }

         if ( ( bufferSizeForCurrentTransfer != 0U ) && ( ata_protocol == ATA_PROTOCOL_PO ) )
         {
            memcpy( pcbuffer, ( pXStoreATADeviceCommand->inBuffer + bufferSizeCompleted ), bufferSizeForCurrentTransfer);
            DBUG_PRINT("storage_disk_partitions_read", ("write() bufferSizeForCurrentTransfer=%d, offset=%d",
                     bufferSizeForCurrentTransfer, \
                     ( (off_t)SectorStart  + (off_t)SectorCountCompleted ) * SECTOR_SIZE ));

            if (pXStoreATADeviceCommand->inAtaRegs->commandReg== XSTORE_ATA_WRITE_SECTOR)
            {
#ifdef __mips__
               ret =  cacheflush(pcbuffer, bufferSizeForCurrentTransfer,DCACHE);
               if(ret == -1)
               {
                  DBUG_PRINT("storage_disk_partitions_read", ("cacheflush() failed, errno = %d", errno));
               }
               else
               {
                  DBUG_PRINT("storage_disk_partitions_read", ("cacheflush() success."));
               }
#else
#if defined(__arm__) || defined(_STORAGE_PLATFORM_ARM)
/*MSCQ868091: Fix for AMS 780 for partition corrupt issue*/
                   {
                       /* this forces a cache flush on ARM assuming the data cache is 16KB */                       
                       volatile static unsigned char dummy[32768]; /*The volatile is there to make sure no smart compiler optimization gets rid of it, 
                       and the static is there so it won't be on the stack and cause a stack overrun instead*/
                       memcpy((void *)&dummy[0],(void *) &dummy[16384], 16384);
                   }
#endif
#endif
            }

            ret = write( fd, pcbuffer, bufferSizeForCurrentTransfer );
            if ( (ret < 0 ) || ( (size_t)ret != bufferSizeForCurrentTransfer ) )
            {
               DBUG_PRINT("storage_disk_partitions_read", ("write() failed, errno = %d, size=%d, offset=%d",
                        errno, bufferSizeForCurrentTransfer, \
                        ( (off_t)SectorStart  + (off_t)SectorCountCompleted ) * SECTOR_SIZE ));
               ui8Status = 1U;
               break;
            }
            else
            {
               DBUG_PRINT("storage_disk_partitions_read", ("write() success. pcbuffer[ %d ] = 0x%x pcbuffer[ %d ] = 0x%x ",
                        bufferSizeForCurrentTransfer-2, pcbuffer[bufferSizeForCurrentTransfer-2],
                        bufferSizeForCurrentTransfer-1, pcbuffer[bufferSizeForCurrentTransfer-1]));
            }
         }


         bufferSizeRemaining -= bufferSizeForCurrentTransfer;
         SectorCountRemaining -= SectorCountForCurrentTransfer;
         SectorCountCompleted += SectorCountForCurrentTransfer;
         bufferSizeCompleted += bufferSizeForCurrentTransfer;
         DBUG_PRINT("storage_disk_partitions_read", ("bufferSizeRemaining = %d \
                  SectorCountRemaining = %d \n SectorCountCompleted = %d bufferSizeCompleted = %d", \
                  bufferSizeRemaining,SectorCountRemaining,SectorCountCompleted,bufferSizeCompleted));
      }

      if ( ui8Status )
      {
         break;
      }

      /* store status us sucess and remaining as 0x00 since not applicable*/
      pXStoreATADeviceCommand->outAtaRegs ->statusReg = 0x50U;


      /*we update sector 0 when want to update partion table,so call ioctl BLKRRPART, 
        to inform kernel to read updated partition table */
#if defined (_STORAGE_LINUX_STB)
      if ((pXStoreATADeviceCommand->inAtaRegs->commandReg== XSTORE_ATA_WRITE_SECTOR) && (SectorStart == 0))
      {
         sync();
         ret = sleep(2U);
         ret = ioctl( fd, BLKRRPART);
         if (ret != 0)
         {
            DBUG_PRINT("storage_ReadWriteSector", ("ioctl() for BLKRRPART failed. errno = %d",errno));
            ui8Status = 1U;
            break;	    	
         }
         sync();
         ret= sleep(4U);
      }
#endif
   } while ( 0 );  

   if ( pcAllocatedBuffer != NULL )   
   {
      STORAGE_FREE (pcAllocatedBuffer);
   }
   if ( fd != -1 )   
   {
      close(fd);
   }
	  
   if ( ui8Status )
   {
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
 * @brief Execute SCSI command
 *
 * @param[in]  pXStoreDeviceInfo - XStoreDeviceInfo(device) information
 * @param[in]  pXStoreScsiDeviceCommand - SCSI command with all registers information
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t storage_scsi_passthrough(const XStoreDeviceInfo * pXStoreDeviceInfo, XStoreScsiDeviceCommand *pXStoreScsiDeviceCommand)
{
   int32_t fd = -1, ret;
#if 0
   int32_t open_flags = (int32_t)((uint32_t)O_RDWR|(uint32_t)O_NONBLOCK);
#else
   int32_t open_flags;
#endif
   uint32_t ui32Flags = 0U;
   uint8_t ui8Status = 0U; 
   struct sg_io_hdr sg_io;
#ifdef _STORAGE_HELPER_DEBUG
#if 0
   int cdb_index;
#endif
#endif

   DBUG_ENTER("storage_scsi_passthrough");

   /* MISRA happy */
   ui32Flags = ((uint32_t)O_RDWR) | ((uint32_t)O_NONBLOCK);
   open_flags = (int32_t)ui32Flags;

   do
   {
      if (pXStoreScsiDeviceCommand == NULL)
      {
         DBUG_PRINT("storage_scsi_passthrough", ("memory for pXStoreScsiDeviceCommand is not allocated"));
         ui8Status = 1U;
         break;
      }

      fd = open(pXStoreDeviceInfo->device.name, open_flags);
      if (fd < 0)
      {
         DBUG_PRINT("storage_scsi_passthrough", ("open() failed for %s, errno = %d", pXStoreDeviceInfo->device.name, errno));
         if (get_errno() == EROFS)
         {
            ui32Flags = ((uint32_t)open_flags) & (~((uint32_t)O_WRONLY));
            open_flags = (int32_t)ui32Flags ;

            fd = open (pXStoreDeviceInfo->device.name, open_flags);
            if (fd < 0)
            {
               DBUG_PRINT("storage_scsi_passthrough", ("open() failed for %s, errno = %d", pXStoreDeviceInfo->device.name, errno));
               ui8Status = 1U;
               break;		 	   
            }
         }
         else
         {
            DBUG_PRINT("storage_scsi_passthrough", ("open() failed for %s, errno = %d", pXStoreDeviceInfo->device.name, errno));
            ui8Status = 1U;
            break;
         }
      }

      memset (&sg_io, 0, sizeof(sg_io));

      sg_io.interface_id    = 'S';
      sg_io.cmdp            = pXStoreScsiDeviceCommand->command.cdb;
      sg_io.cmd_len         = pXStoreScsiDeviceCommand->command.cdbLength;
      sg_io.sbp             =  pXStoreScsiDeviceCommand->sense.requestSenseData;
      sg_io.mx_sb_len       = sizeof(pXStoreScsiDeviceCommand->sense.requestSenseData);

      switch(pXStoreScsiDeviceCommand->command.cdb[0])
      {
         case STORAGE_SCSI_TEST_UNIT_READY: 
         case STORAGE_SCSI_START_STOP_UNIT:
            sg_io.dxferp          = NULL;
            sg_io.dxfer_len       = 0;                
            sg_io.dxfer_direction = SG_DXFER_NONE;
            sg_io.timeout         = STORAGE_SGIO_TIMEOUT;  
            break;
         case STORAGE_SCSI_INQUIRY:
         case STORAGE_SCSI_REQUEST_SENSE:
         case STORAGE_SCSI_READ_6:
         case STORAGE_SCSI_READ_10:
         case STORAGE_SCSI_READ_12:
         case STORAGE_SCSI_READ_16:
         case STORAGE_SCSI_MODE_SENSE_6:
         case STORAGE_SCSI_RECEIVE_DIAGNOSTIC_RESULTS:
         case STORAGE_SCSI_READ_CAPACITY:
         case STORAGE_SCSI_REPORT_LUNS:
            if(pXStoreScsiDeviceCommand->command.cdb[0] == STORAGE_SCSI_MODE_SENSE_6 || pXStoreScsiDeviceCommand->command.cdb[0] == STORAGE_SCSI_MODE_SENSE_10)
            {
               if(pXStoreScsiDeviceCommand->dataLength == 0)
               {
                  sg_io.dxferp          = NULL;
                  sg_io.dxfer_len       = 0;                
                  sg_io.dxfer_direction = SG_DXFER_NONE;
                  sg_io.timeout         = STORAGE_SGIO_TIMEOUT;   
                  break;
               }
            }
            if (pXStoreScsiDeviceCommand->inBuffer== NULL)
            {
               DBUG_PRINT("storage_scsi_passthrough", ("Invalid XStoreScsiDeviceCommand inBuffer parameter. inBuffer is NULL"));
               ui8Status = 1U;
               break;
            }
            sg_io.dxferp          = pXStoreScsiDeviceCommand->inBuffer;
            sg_io.dxfer_len       = pXStoreScsiDeviceCommand->dataLength;
            sg_io.dxfer_direction = SG_DXFER_FROM_DEV;
            sg_io.timeout         = STORAGE_SGIO_TIMEOUT;   /* 20 seconds */
            break;
         case STORAGE_SCSI_WRITE_6:
         case STORAGE_SCSI_WRITE_10:
         case STORAGE_SCSI_WRITE_12:
         case STORAGE_SCSI_WRITE_16:
         case STORAGE_SCSI_MODE_SELECT_6:
         case STORAGE_SCSI_MODE_SELECT_10:
            if(pXStoreScsiDeviceCommand->command.cdb[0] == STORAGE_SCSI_MODE_SELECT_6 || pXStoreScsiDeviceCommand->command.cdb[0] == STORAGE_SCSI_MODE_SELECT_10)
            {
               if(pXStoreScsiDeviceCommand->dataLength == 0)
               {
                  sg_io.dxferp          = NULL;
                  sg_io.dxfer_len       = 0;                
                  sg_io.dxfer_direction = SG_DXFER_NONE;
                  sg_io.timeout         = STORAGE_SGIO_TIMEOUT;   
                  break;
               }
            }
            if (pXStoreScsiDeviceCommand->outBuffer == NULL)
            {
               DBUG_PRINT("storage_scsi_passthrough", ("Invalid XStoreScsiDeviceCommand outBuffer parameter. outBuffer is NULL"));
               ui8Status = 1U;
               break;
            }
            sg_io.dxferp          = pXStoreScsiDeviceCommand->outBuffer;
            sg_io.dxfer_len       = pXStoreScsiDeviceCommand->dataLength;                          /* sg_io.dxfer_len       = sizeof(outbuf); */
            sg_io.dxfer_direction = SG_DXFER_TO_DEV;
            sg_io.timeout         = STORAGE_SGIO_TIMEOUT;   /* 20 seconds */
            break;
         default:
            ui8Status = 1U;
            DBUG_PRINT("storage_scsi_passthrough", ("Invalid pXStoreScsiDeviceCommand->command.cdb[0] = ( 0x%x)",pXStoreScsiDeviceCommand->command.cdb[0]));
            break;
      }
      if ( ui8Status )
      {   
         break;
      }

#ifdef _STORAGE_HELPER_DEBUG
#if 0
      for(cdb_index=0;cdb_index<17;cdb_index++)
         printf("cdb [ %d ] = 0x%x \n",cdb_index,pXStoreScsiDeviceCommand->command.cdb[cdb_index]);
      printf("\n\n==== printing sg_io structure ====\n");
      if(sg_io.dxferp == NULL)
         printf("dxferp(data buffer) is NULL\n");
      if(sg_io.sbp == NULL)
         printf("sbp(sense buffer) is NULL\n");
      if(sg_io.cmdp == NULL)
         printf("cmdp(cdb buffer) is NULL\n");
      if(sg_io.usr_ptr == NULL)
         printf("usr_ptr is NULL\n");

      printf("interface_id = 0x%x\n",(int)sg_io.interface_id);
      printf("dxfer_direction = 0x%x\n",(int)sg_io.dxfer_direction);
      printf("cmd_len = 0x%x\n",(unsigned char)sg_io.cmd_len);
      printf("mx_sb_len = 0x%x\n",(unsigned char)sg_io.mx_sb_len);
      printf("iovec_count = 0x%x\n",(unsigned short)sg_io.iovec_count);
      printf("dxfer_len = 0x%x\n",(unsigned int)sg_io.dxfer_len);
      printf("timeout = 0x%x\n",(unsigned int)sg_io.timeout);
      printf("flags = 0x%x\n",(unsigned int)sg_io.flags);
      printf("pack_id = 0x%x\n",(int)sg_io.pack_id);
      printf("status = 0x%x\n",(unsigned char)sg_io.status);
      printf("masked_status = 0x%x\n",(unsigned char)sg_io.masked_status);
      printf("msg_status = 0x%x\n",(unsigned char)sg_io.msg_status);
      printf("sb_len_wr = 0x%x\n",(unsigned char)sg_io.sb_len_wr);
      printf("host_status = 0x%x\n",(unsigned short)sg_io.host_status);
      printf("driver_status = 0x%x\n",(unsigned short)sg_io.driver_status);
      printf("resid = 0x%x\n",(int)sg_io.resid);
      printf("duration = 0x%x\n",(unsigned int)sg_io.duration);
      printf("info = 0x%x\n",(unsigned int)sg_io.info);    
      printf("======================\n");
#endif
#endif
      ret = ioctl (fd, SG_IO, &sg_io);
      if (ret != 0)
      {
         DBUG_PRINT("storage_scsi_passthrough", ("ioctl SG_IO() failed, ret=%d errno = %d", ret, errno));
         ui8Status = 1U;
         break;
      }

      pXStoreScsiDeviceCommand->status = sg_io.status;

#ifdef _STORAGE_HELPER_DEBUG
      printf("status = 0x%x\n",(unsigned char)sg_io.status);
      printf("masked_status = 0x%x\n",(unsigned char)sg_io.masked_status);
      printf("msg_status = 0x%x\n",(unsigned char)sg_io.msg_status);
      printf("sb_len_wr = 0x%x\n",(unsigned char)sg_io.sb_len_wr);
      printf("host_status = 0x%x\n",(unsigned short)sg_io.host_status);
      printf("driver_status = 0x%x\n",(unsigned short)sg_io.driver_status);
      printf("resid = 0x%x\n",(int)sg_io.resid);
      printf("duration = 0x%x\n",(unsigned int)sg_io.duration);
      printf("info = 0x%x\n",(unsigned int)sg_io.info);  
#endif
   } while ( 0 );  

   if ( fd != -1 )   
   {
      close(fd);
   }
   
   if ( ui8Status )
   {
      DBUG_PRINT("storage_scsi_passthrough", ("Execution failed. Returning failed status."));    
      DBUG_RETURN(-1);
   }
   else
   {
      DBUG_PRINT("storage_scsi_passthrough", ("Executed and Returned succesfully."));
      DBUG_RETURN(0);
   }
}

/**
 ******************************************************************
 *
 * @brief prepare and execute ATA command. It uses two approaches based
 * on HD or SD device.
 * For hd devices, it uses either of
 * HDIO_DRIVE_TASKFILE/HDIO_DRIVE_TASK/HDIO_DRIVE_CMD ioctl
 * to send ATA command.
 * For sg devices, it uses SG_IO to send ATA command using
 * SCSI command ATA Passthrough(16). ATA command is embedded into this
 * SCSI command and passed to SATL layer which delivers the command to 
 * ATA device.
 *
 * @param[in]   pXStoreDeviceInfo - Device information
 * @param[in]   pXStoreATADeviceCommand - ATA command
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t storage_drive_taskfile(const XStoreDeviceInfo * pXStoreDeviceInfo, const XStoreATADeviceCommand * pXStoreATADeviceCommand)
{
   int32_t fd = -1, ret;
#if 0
   int32_t open_flags = (int32_t)((uint32_t)O_RDWR|(uint32_t)O_NONBLOCK);
#else
   int32_t open_flags;
#endif
   size_t bufferSize = 0U;
   uint8_t ata_protocol = 0U;
   uint8_t *buf = NULL;
   ide_task_request_t * pStorageHdioDriveTaskfileHdr = NULL;
   uint32_t                      ui32Flags = 0U;
   uint8_t                    ui8Status = 0U; 
   uint8_t           bIsSG_IO = 0U;
   uint32_t                IsDMAEnabled = 0U;

/*   DBUG_ENTER("storage_drive_taskfile"); */

   /* MISRA happy */
   ui32Flags = ((uint32_t)O_RDWR) | ((uint32_t)O_NONBLOCK);
   open_flags = (int32_t)ui32Flags;

   do
   {
      if ((pXStoreATADeviceCommand == NULL) || 
            (pXStoreATADeviceCommand->inAtaRegs == NULL) || 
            (pXStoreATADeviceCommand->outAtaRegs == NULL))
      {
         DBUG_PRINT("storage_drive_taskfile", ("memory for ATA registers is not allocated"));
         ui8Status = 1U;
         break;
      }
#if 0
      DBUG_PRINT("storage_drive_taskfile", \
            ("INFO##    INPUT## command:[0x%x]  Feature:[0x%x]", \
             pXStoreATADeviceCommand->inAtaRegs->commandReg, pXStoreATADeviceCommand->inAtaRegs->featuresReg));
#endif
      switch (pXStoreATADeviceCommand->inAtaRegs->commandReg)
      {
         case XSTORE_ATA_WRITE_SECTOR:       
         case XSTORE_ATA_READ_SECTOR:           
            {
               ret = storage_ReadWriteSector(pXStoreDeviceInfo, pXStoreATADeviceCommand);
               if (ret != 0)
               {
                  DBUG_PRINT("xstore_PosixReadWrite ", ("xstore_PosixReadWrite () failed"));
                  ui8Status = 1U;
                  break;
               }
               DBUG_RETURN(ret);
            }
		 case STORAGE_ATA_READ_VERIFY_SECTOR:
         case XSTORE_ATA_CHECK_POWER:
         case XSTORE_ATA_FLUSH_CACHE:
         case XSTORE_ATA_FLUSH_CACHE_EXT:
         case XSTORE_ATA_GET_MEDIA_STATUS:
         case XSTORE_ATA_IDLE:
         case XSTORE_ATA_IDLE_IMMEDIATE:
         case XSTORE_ATA_MEDIA_EJECT:
         case XSTORE_ATA_MEDIA_LOCK:
         case XSTORE_ATA_MEDIA_UNLOCK:
         case XSTORE_ATA_SLEEP:
         case XSTORE_ATA_STANDBY:
         case XSTORE_ATA_STANDBY_IMMEDIATE:
            {
               ata_protocol = ATA_PROTOCOL_ND;
               break;
            }
         case XSTORE_ATA_IDENTIFY_DEVICE:
         case XSTORE_ATA_IDENTIFY_PACKET:
            {
               ata_protocol = ATA_PROTOCOL_PI;
               bufferSize = pXStoreATADeviceCommand->dataLength;
               if (pXStoreATADeviceCommand->outBuffer == NULL)
               {
                  DBUG_PRINT("storage_drive_taskfile", ("Invalid XStoreATADeviceCommand outBuffer parameter"));
                  ui8Status = 1U;
                  break;
               }
               break;
            }
         case XSTORE_ATA_DOWNLOAD_MICROCODE:
            {
               ata_protocol = ATA_PROTOCOL_PO;
               bufferSize = pXStoreATADeviceCommand->dataLength;
               if (pXStoreATADeviceCommand->inBuffer == NULL)
               {
                  DBUG_PRINT("storage_drive_taskfile", ("Invalid XStoreATADeviceCommand inBuffer parameter"));
                  ui8Status = 1U;
                  break;
               }
               break;
            }
         case XSTORE_ATA_DEVICE_RESET:
            {
               ata_protocol = ATA_PROTOCOL_DR;
               break;
            }
         case XSTORE_ATA_DEVICE_DIAGNOSTIC:
            {
               ata_protocol = ATA_PROTOCOL_DD;
               break;
            }
         case XSTORE_ATA_PACKET:
            {
               ata_protocol = ATA_PROTOCOL_P;
               break;
            }
         case XSTORE_ATA_SMART:
            {
               switch ((uint8_t)(pXStoreATADeviceCommand->inAtaRegs->featuresReg & 0x00FFU))
               {
                  case STORAGE_SMART_DISABLE:
                  case STORAGE_SMART_AUTOSAVE:
                  case STORAGE_SMART_ENABLE:
                  case STORAGE_SMART_IMMEDIATE_OFFLINE:
                  case STORAGE_SMART_STATUS:
                  case STORAGE_SMART_SAVE:
                  case STORAGE_SMART_AUTO_OFFLINE:          
                     {
                        break;
                     }
                  case STORAGE_SMART_READ_THRESHOLDS:
                  case STORAGE_SMART_READ_VALUES:
                  case STORAGE_SMART_READ_LOG_SECTOR:
                     {
                        bufferSize = pXStoreATADeviceCommand->dataLength;
                        if (pXStoreATADeviceCommand->outBuffer == NULL)
                        {
                           DBUG_PRINT("storage_drive_taskfile", ("Invalid XStoreATADeviceCommand outBuffer parameter"));
                           ui8Status = 1U;
                           break;
                        }
                        break;
                     }
                  case STORAGE_SMART_WRITE_THRESHOLDS:
                  case STORAGE_SMART_WRITE_LOG_SECTOR:
                     {
                        bufferSize = pXStoreATADeviceCommand->dataLength;
                        if (pXStoreATADeviceCommand->inBuffer == NULL)
                        {
                           DBUG_PRINT("storage_drive_taskfile", ("Invalid XStoreATADeviceCommand inBuffer parameter"));
                           ui8Status = 1U;
                           break;
                        }
                        break;
                     }
                  default:
                     {
                        DBUG_PRINT("storage_drive_taskfile", ("featuresReg value 0x%x does not exist"       \
                                 " for commandReg = 0x%x",                                               \
                                 (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->featuresReg & 0x00FFU),    \
                                 pXStoreATADeviceCommand->inAtaRegs->commandReg));
                        ui8Status = 1U;
                        break;
                     }
               }
               break;      
            }
         default:
            {
               DBUG_PRINT("storage_drive_taskfile", ("commandReg value 0x%x does not exist", \
                        pXStoreATADeviceCommand->inAtaRegs->commandReg));
               ui8Status = 1U;
               break;
            }
      }

      if ( ui8Status )
      {
         break;
      }

      fd = open(pXStoreDeviceInfo->device.name, open_flags);
      if (fd < 0)
      {
         if (get_errno() == EROFS)
         {
            ui32Flags = ((uint32_t)open_flags) & (~((uint32_t)O_WRONLY));
            open_flags = (int32_t)ui32Flags ;

            fd = open (pXStoreDeviceInfo->device.name, open_flags);
            if (fd < 0)
            {
               DBUG_PRINT("storage_drive_taskfile", ("open() failed for %s, errno = %d", \
                        pXStoreDeviceInfo->device.name, errno));
               ui8Status = 1U;
               break;
            }
         }
         else
         {
            DBUG_PRINT("storage_drive_taskfile", ("open() failed for %s, errno = %d", \
                     pXStoreDeviceInfo->device.name, errno));
            ui8Status = 1U;
            break;
         }
      }

      if (strstr(pXStoreDeviceInfo->device.name, "hd"))
      {
         DBUG_PRINT("storage_drive_taskfile", ("Use Taskfile"));
         bIsSG_IO = 0U;
      }
      else if (strstr(pXStoreDeviceInfo->device.name, "sd"))
      {
         DBUG_PRINT("storage_drive_taskfile", ("Use ATA PASSTHROUGH"));
         bIsSG_IO = 1U;
      }
      else
      {
         DBUG_PRINT("storage_drive_taskfile", ("Error occurred which shouldn't happen"));
         ui8Status = 1U;
         break;
      }

      if(bIsSG_IO == 0) /*HD*/ 
      {
         if ( pXStoreATADeviceCommand->inAtaRegs->commandReg == XSTORE_ATA_DEVICE_RESET )  
         {
            buf  = (uint8_t *)STORAGE_MALLOC(3U);
            if (buf == NULL)
            {
               DBUG_PRINT("storage_drive_taskfile", ("malloc() failed, errno = %d", errno));
               ui8Status = 1U;
               break;
            }
            memset ( buf, 0x00, 3U );
            buf[0] = pXStoreATADeviceCommand->inAtaRegs->commandReg;  /* command id*/

            ret = ioctl(fd, HDIO_DRIVE_RESET, buf );
            if (ret != 0)
            {
               DBUG_PRINT("storage_drive_taskfile", ("ioctl  HDIO_DRIVE_RESET() failed, errno = %d", errno));
               ui8Status = 1U;
               break;
            }

            ret =  ioctl(fd, HDIO_GET_DMA, &IsDMAEnabled);
            if (ret != 0)
            {
               DBUG_PRINT("storage_drive_taskfile", ("ioctl  HDIO_GET_DMA() failed, errno = %d", errno));
               ui8Status = 1U;
               break;
            }
            DBUG_PRINT("storage_drive_taskfile", \
                  ("INFO## After Device reset and before Enabling DMA Is_DMA_Enabled [%u]", IsDMAEnabled));

            IsDMAEnabled = 1U;

            ret =  ioctl(fd, HDIO_SET_DMA, IsDMAEnabled);
            if (ret != 0)
            {
               DBUG_PRINT("storage_drive_taskfile", ("ioctl  HDIO_SET_DMA() failed, errno = %d", errno));
               ui8Status = 1U;
               break;
            }

            ret =  ioctl(fd, HDIO_GET_DMA, &IsDMAEnabled);
            if (ret != 0)
            {
               DBUG_PRINT("storage_drive_taskfile", ("ioctl  HDIO_GET_DMA() failed, errno = %d", errno));
               ui8Status = 1U;
               break;
            }
            DBUG_PRINT("storage_drive_taskfile", ("INFO## After Enabling DMA Is_DMA_Enabled[%u]", IsDMAEnabled));
         }
         else if  ( pXStoreATADeviceCommand->inAtaRegs->commandReg == XSTORE_ATA_SMART ) 
         {
            if ( ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_READ_VALUES ) 
                  || ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_ENABLE )
                  || ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_DISABLE )  
                  || ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_READ_LOG_SECTOR )
                  || ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_READ_THRESHOLDS ) 
                  || ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_WRITE_THRESHOLDS ) 
                  || ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_WRITE_LOG_SECTOR ) )
            {
               buf  = (uint8_t *)STORAGE_MALLOC(4U + bufferSize);
               if (buf == NULL)
               {
                  DBUG_PRINT("storage_drive_taskfile", ("malloc() failed, errno = %d", errno));
                  ui8Status = 1U;
                  break;
               }

               buf[0] = pXStoreATADeviceCommand->inAtaRegs->commandReg;  /*command id */
               buf[1] = (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->sectorNumberReg & 0x00FFU); /* LBA low */
               buf[2] = (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->featuresReg & 0x00FFU);   /* feature id */
               buf[3] = (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->sectorCountReg & 0x00FFU); /* number of sectors */

               if ( ( ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_WRITE_THRESHOLDS ) 
                        || ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_WRITE_LOG_SECTOR )  )                 
                     && (bufferSize != 0U ) )
               {
                  memcpy( buf + 4, pXStoreATADeviceCommand->inBuffer, bufferSize);
               }
               ret = ioctl(fd, HDIO_DRIVE_CMD, buf );
               if (ret != 0)
               {
                  DBUG_PRINT("storage_drive_taskfile", ("ioctl ATA_SMART HDIO_DRIVE_TASK() failed, errno = %d", errno));
                  ui8Status = 1U;
                  break;
               }

               /* statusReg register */
               pXStoreATADeviceCommand->outAtaRegs->statusReg       = buf[0];
               /* errorReg register */
               pXStoreATADeviceCommand->outAtaRegs->errorReg        = buf[1];
               /* sectorNumberReg register */
               pXStoreATADeviceCommand->outAtaRegs->sectorNumberReg = buf[2];

               if ( ( ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_READ_VALUES ) 
                        || ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_READ_THRESHOLDS ) 
                        || ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_READ_LOG_SECTOR )  )                  
                     && (bufferSize != 0U ) )
               {
                  memcpy(pXStoreATADeviceCommand->outBuffer, buf + 4, bufferSize);
               }

#if defined (_STORAGE_HELPER_DEBUG)
               if (bufferSize != 0U)
               {
                  dumpBuf( buf + 4U, bufferSize);
               }
#endif /*_STORAGE_HELPER_DEBUG */

            }    
            else
            {
				if ( ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_STATUS ) 
                  || ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_IMMEDIATE_OFFLINE ) 
                  || ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_AUTOSAVE ) 
                  || ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_SAVE )
                  || ( pXStoreATADeviceCommand->inAtaRegs->featuresReg == STORAGE_SMART_AUTO_OFFLINE ) )
	            {
	               buf  = (uint8_t *)STORAGE_MALLOC(7U);
	               if (buf == NULL)
	               {
	                  DBUG_PRINT("storage_drive_taskfile", ("malloc() failed, errno = %d", errno));
	                  ui8Status = 1U;
	                  break;
	               }

	               buf[0] = pXStoreATADeviceCommand->inAtaRegs->commandReg;                      /*  command id */
	               buf[1] = (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->featuresReg & 0x00FFU);   /*  feature id */
	               buf[2] = (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->sectorCountReg & 0x00FFU);   /*  number of sectors */
	               buf[3] = (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->sectorNumberReg& 0x00FFU); /*  LBA low */
	               buf[4] = (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->cylLowReg & 0x00FFU);          /*  LBA mid */
	               buf[5] = (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->cylHighReg & 0x00FFU);         /*  LBA high */
	               buf[6] = pXStoreATADeviceCommand->inAtaRegs->devHeadReg;                            /*  device select */

	               ret = ioctl(fd, HDIO_DRIVE_TASK, buf );
	               if (ret != 0)
	               {
	                  DBUG_PRINT("storage_drive_taskfile", ("ioctl ATA_SMART HDIO_DRIVE_TASK() failed, errno = %d", errno));
	                  ui8Status = 1U;
	                  break;
	               }

	               /* statusReg register */
	               pXStoreATADeviceCommand->outAtaRegs->statusReg       =  buf[0];
	               /* errorReg register */
	               pXStoreATADeviceCommand->outAtaRegs->errorReg        =    buf[1];
	               /* sectorCountrReg register */
	               pXStoreATADeviceCommand->outAtaRegs->sectorCountReg = buf[2];
	               /* sectorNumberReg register */
	               pXStoreATADeviceCommand->outAtaRegs->sectorNumberReg = buf[3];
	               /* cylLowReg register */
	               pXStoreATADeviceCommand->outAtaRegs->cylLowReg       = buf[4];
	               /* cylHighReg register */
	               pXStoreATADeviceCommand->outAtaRegs->cylHighReg      = buf[5];
	               /* devHeadReg register */
	               pXStoreATADeviceCommand->outAtaRegs->devHeadReg      = buf[6];
	            }
#if defined (_STORAGE_HELPER_DEBUG)				
				else
				{
				   DBUG_PRINT("storage_drive_taskfile", (" This SMART command Yet to be Implemented"));
				}				
#endif				
            }
         }
         else
         {
            pStorageHdioDriveTaskfileHdr = (ide_task_request_t *)STORAGE_MALLOC(sizeof(ide_task_request_t) + bufferSize);
            if (pStorageHdioDriveTaskfileHdr == NULL)
            {
               DBUG_PRINT("storage_drive_taskfile", ("malloc() failed, errno = %d", errno));
               ui8Status = 1U;
               break;
            }
            DBUG_PRINT_MEM("storage_drive_taskfile", pStorageHdioDriveTaskfileHdr);
            memset(pStorageHdioDriveTaskfileHdr, 0, sizeof(ide_task_request_t) + bufferSize);

            /* by default : req_cmd = IDE_DRIVE_TASK_NO_DATA (0) */
            /*              data_phase = TASKFILE_NO_DATA (0)    */
            if (ata_protocol == ATA_PROTOCOL_PI)
            {
               pStorageHdioDriveTaskfileHdr->req_cmd = IDE_DRIVE_TASK_IN;
               pStorageHdioDriveTaskfileHdr->data_phase = TASKFILE_IN;
               pStorageHdioDriveTaskfileHdr->in_size = bufferSize;
            }

            if (ata_protocol == ATA_PROTOCOL_PO)
            {
               pStorageHdioDriveTaskfileHdr->req_cmd = IDE_DRIVE_TASK_OUT;
               pStorageHdioDriveTaskfileHdr->data_phase = TASKFILE_OUT;
               pStorageHdioDriveTaskfileHdr->out_size = bufferSize;
            }

            /** IN Registers **/
            /* devControlReg register */
            /* featuresReg register */
            pStorageHdioDriveTaskfileHdr->io_ports[1] = (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->featuresReg & 0x00FFU);
            /* sectorCountReg register */
            pStorageHdioDriveTaskfileHdr->io_ports[2] = (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->sectorCountReg & 0x00FFU);
            /* sectorNumberReg register */
            pStorageHdioDriveTaskfileHdr->io_ports[3] = (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->sectorNumberReg & 0x00FFU);
            /* cylLowReg register */
            pStorageHdioDriveTaskfileHdr->io_ports[4] = (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->cylLowReg & 0x00FFU);
            /* cylHighReg register */
            pStorageHdioDriveTaskfileHdr->io_ports[5] = (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->cylHighReg & 0x00FFU);
            /* devHeadReg register */
            pStorageHdioDriveTaskfileHdr->io_ports[6] = pXStoreATADeviceCommand->inAtaRegs->devHeadReg;
            /* commandReg register */
            pStorageHdioDriveTaskfileHdr->io_ports[7] = pXStoreATADeviceCommand->inAtaRegs->commandReg;

            /** setting OUT flags **/
            switch (pXStoreATADeviceCommand->inAtaRegs->commandReg)
            {
               case XSTORE_ATA_DOWNLOAD_MICROCODE:
                  {
                     pStorageHdioDriveTaskfileHdr->out_flags.all = 0x00BEU;
                     break;
                  }
               case XSTORE_ATA_IDLE:
               case XSTORE_ATA_STANDBY:
                  {
                     pStorageHdioDriveTaskfileHdr->out_flags.all = 0x0084U;
                     break;
                  }
               case XSTORE_ATA_PACKET:
                  {
                     pStorageHdioDriveTaskfileHdr->out_flags.all = 0x00B6U;
                     break;
                  }
               default:
                  {
                     pStorageHdioDriveTaskfileHdr->out_flags.all = 0x0080U;
                     break;
                  }
            }
            if ( ui8Status )
            {
               break;
            }

            /* For the moment, all protocols are allowed except the following */
            if (ata_protocol != ATA_PROTOCOL_P)
            {
               ret = ioctl(fd, HDIO_DRIVE_TASKFILE, pStorageHdioDriveTaskfileHdr);
               if (ret != 0)
               {
                  DBUG_PRINT("storage_drive_taskfile", ("ioctl HDIO_DRIVE_TASKFILE() failed, errno = %d", errno));
                  ui8Status = 1U;
                  break;
               }
            }
            else
            {
               DBUG_PRINT("storage_drive_taskfile", ("it's not a ATAPI device"));
               ui8Status = 1U;
               break;
            }

            /** OUT Registers **/
            /* devHeadReg register */
            pXStoreATADeviceCommand->outAtaRegs->devHeadReg      = pStorageHdioDriveTaskfileHdr->io_ports[6];
            /* errorReg register */
            pXStoreATADeviceCommand->outAtaRegs->errorReg        = pStorageHdioDriveTaskfileHdr->io_ports[1];
            /* cylHighReg register */
            pXStoreATADeviceCommand->outAtaRegs->cylHighReg      = (uint16_t)pStorageHdioDriveTaskfileHdr->io_ports[5];
            /* cylLowReg register */
            pXStoreATADeviceCommand->outAtaRegs->cylLowReg       = (uint16_t)pStorageHdioDriveTaskfileHdr->io_ports[4];
            /* sectorCountReg register */
            pXStoreATADeviceCommand->outAtaRegs->sectorCountReg  = (uint16_t)pStorageHdioDriveTaskfileHdr->io_ports[2];
            /* sectorNumberReg register */
            pXStoreATADeviceCommand->outAtaRegs->sectorNumberReg = (uint16_t)pStorageHdioDriveTaskfileHdr->io_ports[3];
            /* statusReg register */
            pXStoreATADeviceCommand->outAtaRegs->statusReg       = (uint16_t)pStorageHdioDriveTaskfileHdr->io_ports[7];

            if ((ata_protocol == ATA_PROTOCOL_PI) && (bufferSize != 0U))
            {
               memcpy(pXStoreATADeviceCommand->outBuffer, (unsigned char *)pStorageHdioDriveTaskfileHdr + sizeof(ide_task_request_t), bufferSize);
            }

#if defined (_STORAGE_HELPER_DEBUG)
            if (bufferSize != 0U)
            {
               dumpBuf((unsigned char *)pStorageHdioDriveTaskfileHdr + sizeof(ide_task_request_t), bufferSize);
            }
#endif
         }
      }
      else 
      {
	  	if(bIsSG_IO == 1)   /* ATA PASSTHROUGH */
      {
         struct sg_io_hdr sg_io;
         uint8_t cdb[16];
         uint8_t sense[32];
         uint8_t  dev = 0, command = 0;
         uint16_t features = 0,sector_count = 0,LBA_Low = 0,LBA_Mid = 0, LBA_High = 0;
         int protocol = 0, chk_cond = 0, t_dir = 0, byte_block = 0,t_length = 0;		 
         #if 0
		 #ifdef def _STORAGE_HELPER_DEBUG         
         int cdb_index;
		 #endif
         #endif

         memset (&sg_io, 0, sizeof(sg_io));
         memset (cdb, 0, sizeof(cdb));
         memset (sense, 0, sizeof(sense));

         sg_io.interface_id    = 'S';
         sg_io.cmdp            = cdb;
         sg_io.cmd_len         = sizeof(cdb);
         sg_io.sbp             = sense;
         sg_io.mx_sb_len       = sizeof(sense);

         /*
            ==========      PDM fills Registers like this.   =============================
            l_inReg.featuresReg = (uint16_t)0xFF;
            l_inReg.sectorCountReg = 0x01U;

            l_inReg.sectorNumberReg = (uint16_t )(sector&0x000000FFU);   // LBA low - sector address (0) 
            l_inReg.cylLowReg = (uint16_t )((sector&0x0000FF00U)>>8);  // LBA mid - sector address (0) 
            l_inReg.cylHighReg = (uint16_t )((sector&0x00FF0000U)>>16); // LBA high - sector address (0) 
            l_inReg.devHeadReg = (uint8_t)0x40U | (uint8_t)((sector&0x0F000000U)>>24); // dev reg

            l_inReg.commandReg = (uint8_t )XSTORE_ATA_READ_SECTOR;
          */
         features =pXStoreATADeviceCommand->inAtaRegs->featuresReg; 
         sector_count = pXStoreATADeviceCommand->inAtaRegs->sectorCountReg;

         /*PDM fills the following Regs correctly. You have to just write to the device registers. No parsing is needed. */
         LBA_Low = pXStoreATADeviceCommand->inAtaRegs->sectorNumberReg; /*-- LBA Addressing --*/
         LBA_Mid =  pXStoreATADeviceCommand->inAtaRegs->cylLowReg;         /*-- LBA Addressing --*/
         LBA_High = pXStoreATADeviceCommand->inAtaRegs->cylHighReg;        /*-- LBA Addressing --*/
         dev= pXStoreATADeviceCommand ->inAtaRegs ->devHeadReg;         /*-- LBA Addressing --*/

         command =  pXStoreATADeviceCommand->inAtaRegs->commandReg;

         switch(pXStoreATADeviceCommand->inAtaRegs->commandReg)
         {
            case XSTORE_ATA_DEVICE_RESET:
            case XSTORE_ATA_DEVICE_DIAGNOSTIC:  
            case XSTORE_ATA_FLUSH_CACHE:
                case XSTORE_ATA_FLUSH_CACHE_EXT:
            case XSTORE_ATA_GET_MEDIA_STATUS:
            case XSTORE_ATA_MEDIA_EJECT:
            case XSTORE_ATA_MEDIA_LOCK:
            case XSTORE_ATA_MEDIA_UNLOCK:
            case XSTORE_ATA_IDLE:
            case XSTORE_ATA_IDLE_IMMEDIATE:
            case XSTORE_ATA_STANDBY:
            case XSTORE_ATA_STANDBY_IMMEDIATE:
            case XSTORE_ATA_SLEEP:
            case XSTORE_ATA_CHECK_POWER:
			case STORAGE_ATA_READ_VERIFY_SECTOR:
               {
                  sg_io.dxferp          = NULL;
                  sg_io.dxfer_len       = 0;                
                  sg_io.dxfer_direction = SG_DXFER_NONE;
                  sg_io.timeout         = STORAGE_SGIO_TIMEOUT;   

                  protocol = STORAGE_ATAPST_CDBFLD_PROT_NON_DATA;
                  chk_cond = RET_ATAREGINFO_ALWAYS; t_dir = APP_CLIENT_TO_DEV;  byte_block = TRANSFER_BYTES; t_length = 0;
               }
               break;
            case XSTORE_ATA_IDENTIFY_DEVICE:
            case XSTORE_ATA_IDENTIFY_PACKET:
            case XSTORE_ATA_READ_SECTOR:
               {
                  if (pXStoreATADeviceCommand->outBuffer == NULL)
                  {
                     DBUG_PRINT("storage_drive_taskfile", ("Invalid XStoreATADeviceCommand outBuffer parameter. outBuffer is NULL"));
                     ui8Status = 1U;
                     break;
                  }
                  sg_io.dxferp          = pXStoreATADeviceCommand->outBuffer;
                  sg_io.dxfer_len       = pXStoreATADeviceCommand->dataLength;
                  sg_io.dxfer_direction = SG_DXFER_FROM_DEV;
                  sg_io.timeout         = STORAGE_SGIO_TIMEOUT;   /* 5 seconds */

                  protocol = STORAGE_ATAPST_CDBFLD_PROT_PIO_DATA_IN;
                  chk_cond = RET_ATAREGINFO_ALWAYS; t_dir = DEV_TO_APP_CLIENT;  byte_block = TRANSFER_BLOCKS; t_length = 2; 
               }
               break;
            case XSTORE_ATA_DOWNLOAD_MICROCODE:
            case XSTORE_ATA_WRITE_SECTOR:
               {
                  if (pXStoreATADeviceCommand->inBuffer == NULL)
                  {
                     DBUG_PRINT("storage_drive_taskfile", ("Invalid XStoreATADeviceCommand inBuffer parameter. inBuffer is NULL"));
                     ui8Status = 1U;
                     break;
                  }
                  sg_io.dxferp          = pXStoreATADeviceCommand->inBuffer;
                  sg_io.dxfer_len       = pXStoreATADeviceCommand->dataLength;                           /* sg_io.dxfer_len       = sizeof(outbuf); */
                  sg_io.dxfer_direction = SG_DXFER_TO_DEV;
                  sg_io.timeout         = STORAGE_SGIO_TIMEOUT;   /* 20 seconds */

                  protocol = STORAGE_ATAPST_CDBFLD_PROT_PIO_DATA_OUT;
                  chk_cond = RET_ATAREGINFO_ALWAYS ; t_dir = APP_CLIENT_TO_DEV;  byte_block = TRANSFER_BLOCKS; t_length = 2;  
               }
               break;
            case XSTORE_ATA_SMART:
               {
                  switch(features)
                  {
                     case STORAGE_SMART_DISABLE:
                     case STORAGE_SMART_AUTOSAVE:
                     case STORAGE_SMART_ENABLE:
                     case STORAGE_SMART_IMMEDIATE_OFFLINE:
                     case STORAGE_SMART_STATUS:
                     case STORAGE_SMART_SAVE:
                     case STORAGE_SMART_AUTO_OFFLINE:
                        {
                           sg_io.dxferp          = NULL;
                           sg_io.dxfer_len       = 0;                
                           sg_io.dxfer_direction = SG_DXFER_NONE;
                           sg_io.timeout         = STORAGE_SGIO_TIMEOUT;   

                           protocol = STORAGE_ATAPST_CDBFLD_PROT_NON_DATA;
                           chk_cond = RET_ATAREGINFO_ALWAYS ; t_dir = APP_CLIENT_TO_DEV;  byte_block = TRANSFER_BYTES; t_length = 0; 
                        }
                        break;
                     case STORAGE_SMART_READ_LOG_SECTOR:
                     case STORAGE_SMART_READ_VALUES:
                     case STORAGE_SMART_READ_THRESHOLDS:
                        {
                           if (pXStoreATADeviceCommand->outBuffer == NULL)
                           {
                              DBUG_PRINT("storage_drive_taskfile", ("Invalid XStoreATADeviceCommand outBuffer parameter. outBuffer is NULL"));
                              ui8Status = 1U;
                              break;
                           }
                           sg_io.dxferp          = pXStoreATADeviceCommand->outBuffer;
                           sg_io.dxfer_len       = pXStoreATADeviceCommand->dataLength;
                           sg_io.dxfer_direction = SG_DXFER_FROM_DEV;
                           sg_io.timeout         = STORAGE_SGIO_TIMEOUT;   /* 5 seconds */

                           protocol = STORAGE_ATAPST_CDBFLD_PROT_PIO_DATA_IN;
                           chk_cond = RET_ATAREGINFO_ALWAYS ; t_dir = DEV_TO_APP_CLIENT;  byte_block = TRANSFER_BLOCKS; t_length = 2; 
                        }
                        break;
                     case STORAGE_SMART_WRITE_LOG_SECTOR:
                     case STORAGE_SMART_WRITE_THRESHOLDS:
                        {
                           if (pXStoreATADeviceCommand->inBuffer == NULL)
                           {
                              DBUG_PRINT("storage_drive_taskfile", ("Invalid XStoreATADeviceCommand inBuffer parameter. inBuffer is NULL"));
                              ui8Status = 1U;
                              break;
                           }
                           sg_io.dxferp          = pXStoreATADeviceCommand->inBuffer;
                           sg_io.dxfer_len       = pXStoreATADeviceCommand->dataLength;                           /* sg_io.dxfer_len       = sizeof(outbuf); */
                           sg_io.dxfer_direction = SG_DXFER_TO_DEV;
                           sg_io.timeout         = STORAGE_SGIO_TIMEOUT;   /* 20 seconds */

                           protocol = STORAGE_ATAPST_CDBFLD_PROT_PIO_DATA_OUT;
                           chk_cond = RET_ATAREGINFO_ALWAYS; t_dir = APP_CLIENT_TO_DEV;  byte_block = TRANSFER_BLOCKS; t_length = 2;  
                        }
                        break;
                     default:
                        {
                           DBUG_PRINT("storage_drive_taskfile", ("featuresReg value 0x%x does not exist"       \
                                    " for commandReg = 0x%x",                                               \
                                    (uint8_t)(pXStoreATADeviceCommand->inAtaRegs->featuresReg & 0x00FFU),    \
                                    pXStoreATADeviceCommand->inAtaRegs->commandReg));
                           ui8Status = 1U;
                        }
                        break;

                  }
                  break;
               }
            default:
               {
                  DBUG_PRINT("storage_drive_taskfile", ("commandReg value 0x%x does not exist", pXStoreATADeviceCommand->inAtaRegs->commandReg));
                  ui8Status = 1U;
                  break;
               }
         }

         if ( ui8Status )
         {
            break;
         }

         if(pXStoreATADeviceCommand->inAtaRegs->commandReg == XSTORE_ATA_DEVICE_RESET)
         {
            protocol = 9;
         }
         else
         {
		 	if(pXStoreATADeviceCommand->inAtaRegs->commandReg == XSTORE_ATA_DEVICE_DIAGNOSTIC)
		 	{
            	protocol = 8;
		 	}
         }

#if 0
def _STORAGE_HELPER_DEBUG
         printf("ATAInRegisters registers :\n"                                   \
               "  commandReg      = 0x%x,\n  devControlReg   = 0x%x,\n"        \
               "  devHeadReg      = 0x%x,\n  cylHighReg      = 0x%x,\n"        \
               "  cylLowReg       = 0x%x,\n  featuresReg     = 0x%x,\n"        \
               "  sectorCountReg  = 0x%x,\n  sectorNumberReg = 0x%x\n",        \
               pXStoreATADeviceCommand->inAtaRegs->commandReg, pXStoreATADeviceCommand->inAtaRegs->devControlReg,        \
               pXStoreATADeviceCommand->inAtaRegs->devHeadReg, pXStoreATADeviceCommand->inAtaRegs->cylHighReg,           \
               pXStoreATADeviceCommand->inAtaRegs->cylLowReg, pXStoreATADeviceCommand->inAtaRegs->featuresReg,           \
               pXStoreATADeviceCommand->inAtaRegs->sectorCountReg, pXStoreATADeviceCommand->inAtaRegs->sectorNumberReg);

         printf("protocol = 0x%x chk_cond = 0x%x t_dir = 0x%x byte_block = 0x%x t_length=0x%x\n", \
               (uint8_t)protocol,(uint8_t)chk_cond,(uint8_t)t_dir,(uint8_t)byte_block,(uint8_t)t_length);
         printf("features = 0x%x sector_count = 0x%x LBA_Low = 0x%x LBA_Mid = 0x%x LBA_High = 0x%x dev = 0x%x command = 0x%x\n",\
               (uint16_t)features,(uint16_t)sector_count,(uint16_t)LBA_Low,(uint16_t)LBA_Mid,(uint16_t)LBA_High,(uint8_t)dev,(uint8_t)command);
#endif
         /* Prepare ATA PASS-THROUGH COMMAND (16) command */
         cdb[0] = STORAGE_PASSTHROUGH_ATA16_COMMAND;                          
         cdb[1] = (((unsigned int)protocol) << 1);             				  
         cdb[2] =  (((unsigned int)chk_cond) << 5) | (((unsigned int)t_dir) << 3) | (((unsigned int)byte_block) << 2) | ((unsigned int)t_length);		 
         cdb[3] =(uint8_t) (features >> 8);
         cdb[4] =(uint8_t) (features & 0x00FFU);            
         cdb[5] = (uint8_t) (sector_count >> 8);
         cdb[6] = (uint8_t) (sector_count & 0x00FFU);                     
         cdb[7] = (uint8_t) (LBA_Low >> 8);
         cdb[8] = (uint8_t) (LBA_Low & 0x00FFU);
         cdb[9] = (uint8_t) (LBA_Mid >> 8);
         cdb[10] =(uint8_t) (LBA_Mid & 0x00FFU);
         cdb[11] =(uint8_t) (LBA_High >> 8);
         cdb[12] =(uint8_t) (LBA_High & 0x00FFU);
         cdb[13] = dev;
         cdb[14] = command;    

#if 0
def _STORAGE_HELPER_DEBUG
         for(cdb_index=0;cdb_index<17;cdb_index++)
            printf("cdb [ %d ] = 0x%x \n",cdb_index,cdb[cdb_index]);
         printf("\n\n==== printing sg_io structure ====\n");
         if(sg_io.dxferp == NULL)
            printf("dxferp(data buffer) is NULL\n");
         if(sg_io.sbp == NULL)
            printf("sbp(sense buffer) is NULL\n");
         if(sg_io.cmdp == NULL)
            printf("cmdp(cdb buffer) is NULL\n");
         if(sg_io.usr_ptr == NULL)
            printf("usr_ptr is NULL\n");

         printf("interface_id = 0x%x\n",(int)sg_io.interface_id);
         printf("dxfer_direction = 0x%x\n",(int)sg_io.dxfer_direction);
         printf("cmd_len = 0x%x\n",(unsigned char)sg_io.cmd_len);
         printf("mx_sb_len = 0x%x\n",(unsigned char)sg_io.mx_sb_len);
         printf("iovec_count = 0x%x\n",(unsigned short)sg_io.iovec_count);
         printf("dxfer_len = 0x%x\n",(unsigned int)sg_io.dxfer_len);
         printf("timeout = 0x%x\n",(unsigned int)sg_io.timeout);
         printf("flags = 0x%x\n",(unsigned int)sg_io.flags);
         printf("pack_id = 0x%x\n",(int)sg_io.pack_id);
         printf("==== printed sg_io structure ====\n");

#endif
         ret = ioctl (fd, SG_IO, &sg_io);
         if (ret != 0)
         {
            DBUG_PRINT("storage_drive_taskfile", ("ioctl SG_IO() failed, ret=%d errno = %d", ret, errno));
            ui8Status = 1U;
            break;
         }

#if 0
         printf("status = 0x%x\n",(unsigned char)sg_io.status);
         printf("masked_status = 0x%x\n",(unsigned char)sg_io.masked_status);
         printf("msg_status = 0x%x\n",(unsigned char)sg_io.msg_status);
         printf("sb_len_wr = 0x%x\n",(unsigned char)sg_io.sb_len_wr);
         printf("host_status = 0x%x\n",(unsigned short)sg_io.host_status);
         printf("driver_status = 0x%x\n",(unsigned short)sg_io.driver_status);
         printf("resid = 0x%x\n",(int)sg_io.resid);
         printf("duration = 0x%x\n",(unsigned int)sg_io.duration);
         printf("info = 0x%x\n",(unsigned int)sg_io.info);
#endif
         if(sense[0] == 0x72) /*Descriptor format */
         {
            pXStoreATADeviceCommand->outAtaRegs->statusReg       =  sense[21];
            pXStoreATADeviceCommand->outAtaRegs->errorReg        =   sense[11];
            pXStoreATADeviceCommand->outAtaRegs->sectorCountReg =(uint16_t)((uint16_t)((uint16_t)sense[12] << 8) | (uint16_t)sense[13]);
            pXStoreATADeviceCommand->outAtaRegs->sectorNumberReg =(uint16_t) ((uint16_t)((uint16_t)sense[14] << 8) | (uint16_t)sense[15]);
            pXStoreATADeviceCommand->outAtaRegs->cylLowReg       =(uint16_t)((uint16_t)((uint16_t)sense[16] << 8) | (uint16_t)sense[17]);
            pXStoreATADeviceCommand->outAtaRegs->cylHighReg      =(uint16_t)((uint16_t)((uint16_t)sense[18] << 8) | (uint16_t)sense[19]);
            pXStoreATADeviceCommand->outAtaRegs->devHeadReg      = sense[20];
#if 0			
            DBUG_PRINT("storage_drive_taskfile", \
                  ("Descriptor Format: sense_key = 0x%x Additional_Sense_Code = 0x%x Additional_Sense_Code_Qlf = 0x%x",\
                   (sense[1] & 0x0F),sense[2], sense[3]));
#endif
         }
         else if(sense[0] == 0x70 || sense[0] == 0x71 ) 
         {
            pXStoreATADeviceCommand->outAtaRegs->errorReg  = 4; /*ABRT_BIT_ENABLE */
            pXStoreATADeviceCommand->outAtaRegs->statusReg   =  1; /*ABRT_BIT_ENABLE */
            DBUG_PRINT("storage_drive_taskfile", \
                  ("Fixed Format Response Code. sense_key = 0x%x Additional_Sense_Code = 0x%x Additional_Sense_Code_Qlf = 0x%x",\
                   (sense[2] & 0xFF),sense[12], sense[13]));
         }
         else
         {
             /* MISRA happy */
         }

#if 0
def _STORAGE_HELPER_DEBUG
         printf("ATAOutRegisters: status = 0x%x, error = 0x%x, dev=0x%x, sectorCount = 0x%x,\n"                                  \
         	   "sectorNumber = 0x%x  cylHigh = 0x%x cylLow = 0x%x\n",				\
               pXStoreATADeviceCommand->outAtaRegs->devHeadReg, pXStoreATADeviceCommand->outAtaRegs->errorReg,               \
               pXStoreATADeviceCommand->outAtaRegs->cylHighReg, pXStoreATADeviceCommand->outAtaRegs->cylLowReg,              \
               pXStoreATADeviceCommand->outAtaRegs->sectorCountReg, pXStoreATADeviceCommand->outAtaRegs->sectorNumberReg,    \
               pXStoreATADeviceCommand->outAtaRegs->statusReg);
#endif
      }
   	}
   } while ( 0 );  

   if (pStorageHdioDriveTaskfileHdr != NULL)
   {
      STORAGE_FREE(pStorageHdioDriveTaskfileHdr);
   }
   if (buf!= NULL)
   {
      STORAGE_FREE(buf);
   }
   if ( fd != -1 )   
   {
      close(fd);
   }
   
   if ( ui8Status )
   {
      DBUG_RETURN(-1);
   }
   else
   {
      return(0);
   }
}
#else

/**
 *  stubbed function if _STORAGE_LINUX_STB is not defined
 */ 
int32_t storage_scsi_passthrough(const XStoreDeviceInfo * pXStoreDeviceInfo, XStoreScsiDeviceCommand *pXStoreScsiDeviceCommand)
{
    return -1;
}

int32_t storage_drive_taskfile(const XStoreDeviceInfo * pXStoreDeviceInfo, const XStoreATADeviceCommand * pXStoreATADeviceCommand)
{
    return -1;
}
#endif  /* end of _STORAGE_LINUX_STB */

/*****************************************************************************/
/*** P U B L I C  I N T E R F A C E ******************************************/ 
/*****************************************************************************/
/**
 ******************************************************************
 *
 * @brief Passes a device-specific ATA command to the specified device.
 *
 * @param[in]  device - XStoreDeviceInfo(device) information
 * @param[in]  deviceCommand - ATA command with all registers information
 *
 * @see storage_drive_taskfile()
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_passthrough(const XStoreDeviceInfo * const device,  void * const  deviceCommand)
{
   XStoreDeviceInfo * pXStoreDeviceInfo = NULL;
   int32_t           ret;
   uint8_t           ui8Status = 0U; 

   DBUG_ENTER("xstore_passthrough");

   do
   {
      if (g_storageHelperApiInit != 1)
      {
         DBUG_PRINT("xstore_passthrough", ("Storage Helper API has not been initialised"));
         DBUG_RETURN(-1);
      }

      if ((device == NULL) || (device->device.name == NULL) || (deviceCommand == NULL))
      {
         DBUG_PRINT("xstore_passthrough", ("memory for device is not allocated"));
         DBUG_RETURN(-1);
      }

      ret = storage_mutex_lock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */   
      pXStoreDeviceInfo = listXStoreDeviceInfo_findElemByName(myListXStoreDeviceInfo, device->device);
      if (pXStoreDeviceInfo == NULL)
      {
         DBUG_PRINT("xstore_passthrough", ("no such device"));
         set_errno(ENODEV);
         ui8Status = 1U;
         break;
      }
      else
      {
         DBUG_PRINT("xstore_passthrough", ("deive is ( %s )",device->device.name));
      }
#if 0
      if (pXStoreDeviceInfo->powerState != XSTORE_POWER_NORMAL)
      {
         DBUG_PRINT("xstore_passthrough", ("The device is not in XSTORE_POWER_NORMAL power state"));
         set_errno(EIO);
         ui8Status = 1U;
         break;
      }
#endif

      if (pXStoreDeviceInfo->features & XSTORE_DEVICE_FEATURE_SCSI_PASSTHROUGH)
      {

#if defined (_STORAGE_LINUX_STB)
         {
            XStoreScsiDeviceCommand *pXStoreScsiDeviceCommand = NULL;

            pXStoreScsiDeviceCommand = (XStoreScsiDeviceCommand *)deviceCommand;

            ret = storage_scsi_passthrough(pXStoreDeviceInfo, pXStoreScsiDeviceCommand);

            if (ret != 0)
            {

               DBUG_PRINT("xstore_passthrough", ("storage_scsi_passthrough() failed"));
               ui8Status = 1U;
               break;
            }
            else
            {

               DBUG_PRINT("xstore_passthrough", ("storage_scsi_passthrough() success"));
            }
         }
#endif
      }
      else if (pXStoreDeviceInfo->features & XSTORE_DEVICE_FEATURE_ATA_PASSTHROUGH)
      {
#if defined (_STORAGE_LINUX_STB)
         {
            XStoreATADeviceCommand * pXStoreATADeviceCommand = NULL;

            pXStoreATADeviceCommand = (XStoreATADeviceCommand *)deviceCommand;
            ret = storage_drive_taskfile(pXStoreDeviceInfo, pXStoreATADeviceCommand);
            if (ret != 0)
            {
               DBUG_PRINT("xstore_passthrough", ("storage_drive_taskfile() failed"));
               ui8Status = 1U;
               break;
            }
            else
            {
               DBUG_PRINT("xstore_passthrough", ("storage_drive_taskfile() success"));
            }
         }
#endif
      }
      else
      {
         DBUG_PRINT("xstore_passthrough", ("Unable to perform the command"));
         set_errno(EIO);
         ui8Status = 1U;
         break;          
      }

      if ( ui8Status )
      {
         break;
      }

      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */
   } while (0) ;

   if ( ui8Status )
   {
      ret = storage_mutex_unlock(g_storageGlobalMutexLock);
      ret = ret; /*Avoid MISARA Warning */
      DBUG_RETURN(-1);
   }
   else
   {
      DBUG_RETURN(0);
   }
}

