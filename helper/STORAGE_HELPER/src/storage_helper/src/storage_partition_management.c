/**
 * @file    storage_partiton_management.c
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
 * @project         $project    $
 * @component       $component  $
 * @interface       $filename   $
 * @identifier      $id         $
 * @creation        $date       $
 * @author          $author     $
 * @version         $revision   $
 * @modification    $author:$$date:$$modtime:$
 *
 * @brief   Convert request/response objects into byte array buffer
 *          Convert byte array buffer into request/response objects
 */

/*****************************************************************************/
/*** I N C L U D E S *********************************************************/ 
/*****************************************************************************/
/**
 * Include Files
 */

/*posix headers*/
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <ctype.h>
#include <stropts.h>
#include <errno.h>
#include <stdio.h> /*needed for sprintf*/

#if defined (_STORAGE_WIN32)
#include <private/stbsharddisk.h>
#endif
/* private include */
#include <storage_priv.h>
#include <nds/xstring.h> /* for xstrlcpy */

/*****************************************************************************/
/*** E X T E R N *************************************************************/ 
/*****************************************************************************/
extern listXStoreDeviceInfo * myListXStoreDeviceInfo;

#if defined (_STORAGE_LINUX)
int32_t storage_format_with_ext2(char *dev_name);

#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
#if defined(_STORAGE_NON_MBR_MMC_DEVICE_NAME) && defined(_STORAGE_NON_MBR_MMC_PARTITION_NAME)
extern int32_t storage_non_mbr_partition_info_update(XStorePartitionInfo * pXStorePartitionInfo);
#endif /* _STORAGE_NON_MBR_MMC_DEVICE_NAME && _STORAGE_NON_MBR_MMC_PARTITION_NAME */
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */
#endif

/*****************************************************************************/
/*** S T A T I C *************************************************************/ 
/*****************************************************************************/
#if defined (_STORAGE_LINUX) || defined(_STORAGE_WIN32)
/*
 ******************************************************************
 * @brief Get start sector of a given partition
 *
 *
 * @param[in] diskInfo - disk's all partitions information
 *              is stored in this structure.
 * @param[in]  partNum - partition number for which start sector to be calculated
 * 
 * @return start sector of partition 
 *******************************************************************
*/
uint32_t storage_calculate_disk_params(uint32_t partNum, const storageDiskInfo * diskInfo)
{
   uint32_t s = 0U, c = 0U;
   uint32_t res = 0U;

   DBUG_ENTER("storage_calculate_disk_params");

   s = (uint32_t)diskInfo->storagePartitionTable[partNum]->start_sector & 0x3fU;
   c = (uint32_t)diskInfo->storagePartitionTable[partNum]->start_cylinder | 
      (((uint32_t)diskInfo->storagePartitionTable[partNum]->start_sector & 0xc0U) << 2);

   res = ( s - 1U ) + ( diskInfo->sectors *  \
         (diskInfo->storagePartitionTable[partNum]->start_head + ( diskInfo->heads * c ) ) );

   DBUG_RETURN(res);
}

/**
 *******************************************************************
 * @brief set partition's starting CHS values
 *
 * @param[in] p,diskInfo, sectorNumber
 * @param[out] p gives partition information
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
void storage_set_starting_hsc_params(struct partition_record * p, const storageDiskInfo * diskInfo, uint32_t sectorNumber)
{
   DBUG_ENTER("storage_set_starting_hsc_params");

   p->start_sector = (uint8_t)( sectorNumber % diskInfo->sectors ) + 1U;
   sectorNumber /= diskInfo->sectors;
   p->start_head = (uint8_t)(sectorNumber % diskInfo->heads);
   sectorNumber /= diskInfo->heads;
   p->start_cylinder = (uint8_t)(sectorNumber & 0xFFU);
   p->start_sector |= (uint8_t)((sectorNumber >> 2) & 0xC0U);

   DBUG_VOID_RETURN;
}

/**
 *******************************************************************
 * @brief set partition's ending CHS values
 *
 * @param[in] diskInfo, sectorNumber
 * @param[out] p gives partition information
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
void storage_set_ending_hsc_params(struct partition_record * p, const storageDiskInfo * diskInfo, uint32_t sectorNumber)
{
   DBUG_ENTER("storage_set_ending_hsc_params");

   p->end_sector = (uint8_t)( sectorNumber % diskInfo->sectors ) + 1U;
   sectorNumber /= diskInfo->sectors;
   p->end_head = (uint8_t) (sectorNumber % diskInfo->heads);
   sectorNumber /= diskInfo->heads;
   p->end_cylinder = (uint8_t)(sectorNumber & 0xFFU);
   p->end_sector |= (uint8_t)((sectorNumber >> 2) & 0xC0U);

   DBUG_VOID_RETURN;
}

/**
 *******************************************************************
 * @brief clears partition info in Partition structure( which is an entry
 * in partition table)
 *
 * @param[out] p means partition information
 *
 * @return 0/-1
 *
 *******************************************************************
 */
void storage_clear_partition(struct partition_record * p)
{
   p->status = 0U;
   p->start_head = 0U;
   p->start_sector = 0U;
   p->start_cylinder = 0U;
   p->partition_type = 0U;
   p->end_head = 0U;
   p->end_sector = 0U;
   p->end_cylinder = 0U;
   p->first_sector_LBA = 0U;
   p->num_sectors = 0U;
}

/**
 *******************************************************************
 * @brief Set partition info into Partition structure( which is an entry
 * in partition table)
 *
 * @param[in]  newPartIndex - new partition number
 * @param[in]  p - partition structure representing partition table in MBR/EBR
 * @param[in]  start - start sector of logical partition or EBR(if adding into second entry
 *              of logical partition)
 * @param[in]  stop - End sector of logical partition or EBR(if adding into second entry
 *              of logical partition)
 * @param[in]  sys - partition type(will be EXTENDED if adding into second entry
 *              of logical partition)
 * @param[in]  offset - start offset of MBR/EBR
 * @param[out] diskInfo means disk's all partitions information
               is stored in this structure.
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
void storage_set_partition(int32_t newPartIndex, 
                           struct partition_record * p, 
                           uint32_t start, 
                           uint32_t stop, 
                           uint8_t sys, 
                           uint32_t offset, 
                           storageDiskInfo * diskInfo)
{
   DBUG_ENTER("storage_set_partition");

   p->status = 0U;
   p->partition_type = (unsigned char)sys;
   /*
   For ex, if one log part in an exte part is created like below with fdisk,
   
   Device Boot      Start         End      Blocks  Id System
   /dev/sda1              63         200          69   5 Extended
   /dev/sda5              75         100          13  83 Linux

   Command (m for help): n
   Command action
      e   extended
      p   primary partition (1-4)
   e
   Partition number (1-4): 1
   First sector (63-625142447, default 63): Using default value 63
   Last sector or +size or +sizeM or +sizeK (63-625142447, default 625142447): 200

   Command (m for help): n
   Command action
      l   logical (5 or over)
      p   primary partition (1-4)
   l
   First sector (75-200, default 75): Using default value 75
   Last sector or +size or +sizeM or +sizeK (75-200, default 200): 100
   */
   
   /*
   offset - It is the location where MBR or EBR starts
   start - it is the location where actural (prim/log) part starts
   stop - it is the location where actural (prim/log) part ends
   p->start_sect - this is relative start of the part w.r.t MBR/EBR start
   p->nr_sects - num of actual sectors occupied by the part
   
   offset   start    stop     start_sect     nr_sect
   0        63       200      63             138
   63       75       100      12             26
   */
   
   p->first_sector_LBA = start - offset;
   /*p->nr_sects = stop - start + 1;*/
   p->num_sectors = stop - start;

   
   if ((start / (diskInfo->sectors * diskInfo->heads)) > 1023U)
   {
      start = ( diskInfo->heads * diskInfo->sectors * 1024U ) - 1U;
   }
   storage_set_starting_hsc_params(p, diskInfo, start);

   if ((stop / (diskInfo->sectors * diskInfo->heads)) > 1023U)
   {
      stop = ( diskInfo->heads * diskInfo->sectors * 1024U ) - 1U;
   }
   storage_set_ending_hsc_params(p, diskInfo, stop);

   diskInfo->changed[newPartIndex] = 1;

   DBUG_VOID_RETURN;
}

/**
 *******************************************************************
 * @brief Read logical partitions info from partition tables
 * present in EBR into in storageDiskInfo structure's partition array
 *
 * @param[in] numPart gives logical partition number
 * @param[out] diskInfo - disk's all partitions information
               is stored in this structure.
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t storage_read_extended_partitions(uint32_t numPart, storageDiskInfo * diskInfo)
{
   int32_t ret;
   uint32_t iter;
   struct partition_record * p, * q;

   DBUG_ENTER("storage_read_extended_partitions");

   p = diskInfo->storagePartitionTable[numPart]; /*p points to Extended partition(not logical partition)*/
   
   /*Read partition table entry belonging to Extended partition*/
   diskInfo->storageExtendedPointers[diskInfo->extendedIndex] = diskInfo->storagePartitionTable[diskInfo->extendedIndex];
   if (p->first_sector_LBA == 0U) /*should be morethan 63, sect 0 will have MBR*/
   {
      DBUG_PRINT("storage_read_extended_partitions", ("Bad offset in primary extended partition"));
   }
   else
   {
     /*Extended partion partition type will be set EXTENDED. And also,
       partition type field in second entry of logical partition table(read from EBR) will also be set EXTENDED,
       if next logical partition is linked to this logical partition. Otherwise partition type field 
       in second entry will be 0.
     */
      while (p->partition_type == (uint32_t)EXTENDED)
         /*First time P is Extended partition,
           other times p points two second entry of logical partition*/
      {
         if (diskInfo->partitions >= MAX_PARTITIONS) /* :) */
         {
            DBUG_PRINT("storage_read_extended_partitions", ("Deleting partitions after %d", diskInfo->partitions));
            /* to do */
            storage_clear_partition(diskInfo->storageExtendedPointers[diskInfo->partitions - 1]);
            diskInfo->changed[diskInfo->partitions - 1] = 1;
            DBUG_RETURN(-1);
         }

         /*location of EBR of logical partition*/         
         diskInfo->offsets[diskInfo->partitions] = diskInfo->extendedOffset + p->first_sector_LBA;
         if (diskInfo->extendedOffset == 0U)
         {
            diskInfo->extendedOffset = p->first_sector_LBA;
         }
         
         /* should use llseek or xseek */
         ret = lseek(diskInfo->fd, (off_t)diskInfo->offsets[diskInfo->partitions] * SECTOR_SIZE, SEEK_SET);
         if (ret < 0)
         {
            DBUG_PRINT("storage_read_extended_partitions", ("lseek() failed. errno = %d",errno));
            DBUG_RETURN(-1);
         }

         /*temporary buffer to read EBR*/         
         diskInfo->diskBuffer[diskInfo->partitions] = (char *)STORAGE_MALLOC((size_t)SECTOR_SIZE);
         if (diskInfo->diskBuffer[diskInfo->partitions] == NULL)
         {
            DBUG_PRINT("storage_read_extended_partitions", ("malloc() failed. errno = %d",errno));
            set_errno(ENOMEM);
            DBUG_RETURN(-1);
         }
         DBUG_PRINT_MEM("storage_read_extended_partitions", diskInfo->diskBuffer[diskInfo->partitions]);
         ret = read(diskInfo->fd, diskInfo->diskBuffer[diskInfo->partitions], (size_t)SECTOR_SIZE);
         if (ret != SECTOR_SIZE)
         {
            DBUG_PRINT("storage_read_extended_partitions", ("read() failed. errno = %d",errno));
            DBUG_RETURN(-1);
         }

#ifdef IS_BIG_ENDIAN
         {
            uint8_t cnt;

            for ( cnt =0; cnt < EXTENDED_SECTOR_MAX_PART_TABLE; cnt++ )
            {
               *( storage_start_sector_offset(diskInfo->diskBuffer[diskInfo->partitions], cnt) ) =
                  LE_TO_BE_32( storage_start_sector_offset(diskInfo->diskBuffer[diskInfo->partitions], cnt) );

               *( storage_numofsector_offset(diskInfo->diskBuffer[diskInfo->partitions], cnt) ) =
                  LE_TO_BE_32( storage_numofsector_offset(diskInfo->diskBuffer[diskInfo->partitions], cnt) );
            }
         }
#endif 

         diskInfo->storagePartitionTable[diskInfo->partitions] = NULL;
         diskInfo->storageExtendedPointers[diskInfo->partitions] = NULL;
         /*Both P and q point to first entry of partition table in EBR*/
         p = storage_offset(diskInfo->diskBuffer[diskInfo->partitions], 0U);
         q = storage_offset(diskInfo->diskBuffer[diskInfo->partitions], 0U);

         /*In an EBR,First entry's(in partition table) partition type, 
              will be logical partition's partition type(ex, 0x83).
          Second Entry's partition type will be EXTENDED (0x05) and points to next logical partition
              if next logical parition is connected to it. Otherwise Second entry contains zeroes.*/         
         for (iter = 0U ; iter < 4U ; iter++ )
         {
            /*Make diskInfo->storagePartitionTable point to first entry of EBR.
              Make diskInfo->storageExtendedPointers point to second entry of EBR. */         
            if (p->partition_type == (uint32_t)EXTENDED)
            {
               if (diskInfo->storageExtendedPointers[diskInfo->partitions] != NULL)
               {
                  DBUG_PRINT("storage_read_extended_partitions", \
                        ("Warning: extra link pointer in partition table %d", diskInfo->partitions + 1));
               }
               else
               {
                  diskInfo->storageExtendedPointers[diskInfo->partitions] = p; /*2nd entry of EBR*/
               }
            }
            else
            {
               if (p->partition_type > 0U) 
               {
                  if (diskInfo->storagePartitionTable[diskInfo->partitions] == NULL)
                  {
                     diskInfo->storagePartitionTable[diskInfo->partitions] = p; /*1st entry of EBR*/
                  }
               }
            }
			p++;
         }
         if (diskInfo->storagePartitionTable[diskInfo->partitions] == NULL)
         {
            if (q != diskInfo->storageExtendedPointers[diskInfo->partitions])
            {
               diskInfo->storagePartitionTable[diskInfo->partitions] = q;
            }
            else
            {
               diskInfo->storagePartitionTable[diskInfo->partitions] = q + 1;
            }
         }
         if (diskInfo->storageExtendedPointers[diskInfo->partitions] == NULL)
         {
            if (q != diskInfo->storagePartitionTable[diskInfo->partitions])
            {
               diskInfo->storageExtendedPointers[diskInfo->partitions] = q;
            }
            else
            {
               diskInfo->storageExtendedPointers[diskInfo->partitions] = q + 1;
            }
         }
         p = diskInfo->storageExtendedPointers[diskInfo->partitions++];
      }
   }
   DBUG_RETURN(0);
}

/**
 *******************************************************************
 * @brief Read primary/logical partitions info from partition tables
 * present in MBR/EBR into in storageDiskInfo structure's partition array
 *
 *
 * @param[out] diskInfo - disk's all partitions information
               is stored in this structure.
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t storage_disk_partitions_read(storageDiskInfo * diskInfo)
{
   int32_t ret;
   uint32_t iter;
   char * buffer = NULL;
   struct hd_geometry diskGeometry;
   XStoreDeviceInfo * devInfoElem = NULL;
   DeviceName device;

   DBUG_ENTER("storage_disk_partitions_read");

   diskInfo->partitions = 4; /*Max Primary partitions*/
   for (iter = 0U ; iter < (uint32_t)MAX_PARTITIONS ; iter++)
   {
      diskInfo->storagePartitionTable[iter] = NULL;
      diskInfo->storageExtendedPointers[iter] = NULL;
   }

   /* Get total CHS present on the disk*/
   /*diskInfo->fd = open(devInfoElem->device.name, O_RDWR);*/
   diskInfo->fd = open(diskInfo->deviceName, O_RDWR);
   if (diskInfo->fd < 0)
   {
      DBUG_PRINT("storage_disk_partitions_read", ("open() failed, errno = %d", errno));
      DBUG_RETURN(-1);
   }

   ret = ioctl(diskInfo->fd, HDIO_GETGEO, &diskGeometry);

   if (ret < 0)
   {
      DBUG_PRINT("storage_disk_partitions_read", ("ioctl() for request=HDIO_GETGEO failed, errno = %d", errno));
      DBUG_RETURN(-1);
   }
   diskInfo->heads = diskGeometry.heads;
   diskInfo->sectors = diskGeometry.sectors;

   /* The cylinders field of the hd_geometry is an unsigned short, meaning that on most architectures, this
      ioctl will not return a meaningful value on drives with more than 65535 tracks. */

#if 0  
   diskInfo->cylinders = diskGeometry.cylinders;
#else
   device.name = (char *)STORAGE_MALLOC((uint32_t)strlen(diskInfo->deviceName) + 1U);
   if (device.name == NULL)
   {
      DBUG_PRINT("storage_disk_partitions_read", ("malloc() failed, errno = %d", errno));
      set_errno(ENOMEM);
      DBUG_RETURN(-1);
   }

   strcpy(device.name, diskInfo->deviceName);
   device.length = (uint32_t)strlen(diskInfo->deviceName) + 1U;

   devInfoElem = listXStoreDeviceInfo_findElemByName( myListXStoreDeviceInfo, device );
   sh_free (device.name);

   if (devInfoElem == NULL)
   {
      DBUG_PRINT("storage_disk_partitions_read", ("listXStoreDeviceInfo_findElemByName fails"));
      set_errno(ENODEV);

      DBUG_RETURN(-1);
   }

   /* In case of non _STORAGE_LINUX_STB the value in devInfoElem ->sectorCount  will not be a valid one*/
   if ( devInfoElem ->sectorCount == 0U )
   {
      diskInfo->cylinders = diskGeometry.cylinders;
   }
   else
   {
      diskInfo->cylinders = devInfoElem ->sectorCount / ( diskInfo->heads * diskInfo->sectors );
   }
   DBUG_PRINT("storage_disk_partitions_read", ("disk: H:[%lu] S:[%lu] C:[%lu]   sec_cont:[%llu]"
            , diskInfo->heads
            , diskInfo->sectors 
            , diskInfo->cylinders
            , devInfoElem ->sectorCount));
#endif 

   /* create buffer(RAM) for MBR*/
   if (diskInfo->diskBuffer[0] == NULL)
   {
      /* first init of partition buffer */
      buffer = (char *)STORAGE_MALLOC((size_t)SECTOR_SIZE);
      if (buffer == NULL)
      {
         DBUG_PRINT("storage_disk_partitions_read", ("malloc() failed, errno = %d", errno));
         set_errno(ENOMEM); 
         DBUG_RETURN(-1);
      }
      DBUG_PRINT_MEM("storage_disk_partitions_read", buffer);
      memset(buffer, 0, (size_t)SECTOR_SIZE);

      /* first four partitions */
      for (iter = 0U ; iter < 4U ; iter++)
      {
         diskInfo->diskBuffer[iter] = buffer;
      }
   }
   else
   {
      buffer = diskInfo->diskBuffer[0];
   }
   
   /*Read MBR*/
   ret = read(diskInfo->fd, buffer, (size_t)SECTOR_SIZE);
   if (ret != SECTOR_SIZE)
   {
      DBUG_PRINT("storage_disk_partitions_read", ("read() failed, errno = %d", errno));
      close(diskInfo->fd);
      DBUG_RETURN(-1);
   }

#ifdef IS_BIG_ENDIAN
   {
      uint8_t cnt;

      for ( cnt =0; cnt < MBR_SECTOR_MAX_PART_TABLE; cnt++ )
      {
		/*MSCQ2652320: [SKY#SI-9532] Unaligned memory access in storage helper library.*/
         #ifdef MSCQ2652320
		 uint32_t st_st_sector_offset = LE_TO_BE_32( storage_start_sector_offset(buffer, cnt));         
         *( (uint8_t*) storage_start_sector_offset(buffer, cnt) + 3) = (uint8_t)( st_st_sector_offset );         
         *( (uint8_t*) storage_start_sector_offset(buffer, cnt) + 2) = (uint8_t)( st_st_sector_offset >> 8);         
         *( (uint8_t*) storage_start_sector_offset(buffer, cnt) + 1) = (uint8_t)( st_st_sector_offset >> 16);         
         *( (uint8_t*) storage_start_sector_offset(buffer, cnt) + 0) = (uint8_t)( st_st_sector_offset >> 24);         
		 
         uint32_t st_num_sector_offset = LE_TO_BE_32( storage_numofsector_offset(buffer, cnt));         
         *( (uint8_t*)storage_numofsector_offset(buffer, cnt) + 3) = (uint8_t)(st_num_sector_offset);         
         *( (uint8_t*)storage_numofsector_offset(buffer, cnt) + 2) = (uint8_t)(st_num_sector_offset >> 8);         
         *( (uint8_t*)storage_numofsector_offset(buffer, cnt) + 1) = (uint8_t)(st_num_sector_offset >> 16);         
         *( (uint8_t*)storage_numofsector_offset(buffer, cnt) + 0) = (uint8_t)(st_num_sector_offset >> 24);
		 
		 #else
		  *( storage_start_sector_offset(buffer, cnt) ) =
            LE_TO_BE_32( storage_start_sector_offset(buffer, cnt) );

         *( storage_numofsector_offset(buffer, cnt) ) =
            LE_TO_BE_32( storage_numofsector_offset(buffer, cnt) ); 
		
		 #endif

      }
   }
#endif 

   /* Read Table of primary partitions. Each entry is 16-byte entry representing a partition.
      copy each entry content into the storagePartitionTable structure.
      write partition into the partition table strcure.*/
   for (iter = 0U ; iter < 4U ; iter++)
   {
      diskInfo->storagePartitionTable[iter] = storage_offset(buffer, iter);

      if(diskInfo->storagePartitionTable[iter]->partition_type)
      {
        DBUG_PRINT("storage_disk_partitions_read", ("Device[%s] iter[%X] PartitionType[0x%02X] Status[0x%X] num_sectors[%u]",
                diskInfo->deviceName,
                iter,
                diskInfo->storagePartitionTable[iter]->partition_type,
                diskInfo->storagePartitionTable[iter]->status,
                diskInfo->storagePartitionTable[iter]->num_sectors));
      
          /* read extended partition. There will be only one Extended partition */
          if (diskInfo->storagePartitionTable[iter]->partition_type == (uint32_t)EXTENDED)
          {
             DBUG_PRINT("storage_disk_partitions_read", ("extendedIndex[%d]->[%d]",
                    diskInfo->extendedIndex,
                    iter));

             diskInfo->extendedIndex = (int32_t)iter;
             ret = storage_read_extended_partitions(iter, diskInfo);
             if (ret < 0)
             {
                DBUG_PRINT("storage_disk_partitions_read", ("storage_read_extended_partitions() failed"));
                DBUG_RETURN(-1);
             }
          }
      }
   }
   
   for (iter = 3U ; iter < (uint32_t)diskInfo->partitions ; iter++)
   {
      if (*storage_table_check(diskInfo->diskBuffer[iter]) != PART_TABLE_FLAG)
      {
         DBUG_PRINT("storage_disk_partitions_read", \
               ("invalid flag %04x of partition table %d", *storage_table_check(diskInfo->diskBuffer[iter]), iter + 1U));
         diskInfo->changed[iter] = 1;
      }
   }

   close(diskInfo->fd);
   DBUG_RETURN(0);
}

uint32_t storage_rounded(const storageDiskInfo * diskInfo, uint32_t calcul, uint32_t start)
{
   uint32_t iter;
   if (diskInfo->fullBits == 0U)
   {
      return (calcul);
   }
   while ((iter = calcul + diskInfo->fullBits) <= start)
   {
      calcul = iter;
   }
   return (calcul);
}

/*
 ******************************************************************
 * @brief Get start and end sector of each partition
 *
 *
 * @param[in] diskInfo - disk's all partitions information
 *              is stored in this structure.
 * @param[out]  first - array storaging start sector of each partition
 * @param[out]  last - array storing end sector of each partition
 * @return 0/-1 on success/fail
 *******************************************************************
*/
void storage_check_partition_boundaries(const storageDiskInfo * diskInfo, uint32_t * first, uint32_t * last)
{
   uint32_t iter = 0U, uTmp;
   /*uint32_t max = 256 * 63 * 1024;*/
   uint32_t max = ( diskInfo->heads * diskInfo->sectors * diskInfo->cylinders ) - 1U;
   struct partition_record * p = diskInfo->storagePartitionTable[0];

	while(iter < (uint32_t)diskInfo->partitions)
   {
      if ((p->partition_type == 0U) || (p->partition_type == (uint32_t)EXTENDED))
      {
         first[iter] = max + 1U;
         last[iter] = 0U;
      }
      else
      {
         uTmp = storage_calculate_disk_params(iter , diskInfo);
         first[iter] = storage_rounded(diskInfo, uTmp, p->first_sector_LBA + diskInfo->offsets[iter]);
         last[iter] = ( p->first_sector_LBA + diskInfo->offsets[iter] + p->num_sectors ) - 1U;
      }

	  p = diskInfo->storagePartitionTable[++iter];
   }
}

/**
 ******************************************************************
 * @brief This function deletes a logical/primary partition. Clears
 * an entry in partition table array present in the diskInfo strcture
 * corresponding to the deleted partition. Deleted entry will be occupied 
 * with the next entry in the array(left shift).Later, when client try
 * to finish the session, this diskInfo structure(with deleted partition) 
 * is written into on-disk MBR/EBR.
 *
 * @param[in]  delPart - parition number to be deleted
 *
 * @param[out] diskInfo - disk's all partitions information
               is stored in this structure.
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t storage_delete_partition(int32_t delPart, storageDiskInfo * diskInfo)
{
   struct partition_record * p = diskInfo->storagePartitionTable[delPart], * q = diskInfo->storageExtendedPointers[delPart];

   DBUG_ENTER("storage_delete_partition");

   diskInfo->changed[delPart] = 1;
   if (delPart < 4) /*Delete MBR partition table entry.*/
   {
      if ((p->partition_type == (uint32_t)EXTENDED) && (delPart == diskInfo->extendedIndex))
      {
         while (diskInfo->partitions > 4)
         {
            STORAGE_FREE(diskInfo->diskBuffer[--diskInfo->partitions]);
         }
         diskInfo->storageExtendedPointers[diskInfo->extendedIndex] = NULL; /*All logical partitions access
         Extended partition information with this.*/
         diskInfo->extendedOffset = 0U;
      }
      storage_clear_partition(p);
   }
   else if ((q->partition_type == 0U) && (delPart > 4)) /*Request came to delete the last logical partition*/
   {
      STORAGE_FREE(diskInfo->diskBuffer[--diskInfo->partitions]);
      storage_clear_partition(diskInfo->storageExtendedPointers[--delPart]);
   }
   else if (delPart > 3)
   {
      if (delPart > 4) /*logical partition can be between 2nd and last-but-one*/
      {
       /*2nd entry of a logical partion table should contain EBR address 
         of next logical partition.
         p is 2nd entry of previous logical partition table. Copy into it, contents 
         present in 2nd entry of current(to be deleted) logical partition table */
         
         p = diskInfo->storageExtendedPointers[delPart - 1];
         p->status = 0U;
         p->start_head = q->start_head;
         p->start_sector = q->start_sector;
         p->start_cylinder = q->start_cylinder;
         p->partition_type = (unsigned char)EXTENDED;
         p->end_head = q->end_head;
         p->end_sector = q->end_sector;
         p->end_cylinder = q->end_cylinder;
         p->first_sector_LBA = q->first_sector_LBA;
         p->num_sectors = q->num_sectors;
         diskInfo->changed[delPart - 1] = 1;
      }
      else /*Delete 1st logical partition*/
      {
         diskInfo->storagePartitionTable[5]->first_sector_LBA += diskInfo->offsets[5] - diskInfo->extendedOffset;
         diskInfo->offsets[5] = diskInfo->extendedOffset;
         diskInfo->changed[5] = 1;
      }
      if (diskInfo->partitions > 5)
      {
         diskInfo->partitions--;
         STORAGE_FREE(diskInfo->diskBuffer[delPart]);
         while (delPart < diskInfo->partitions)
         {
            /*shift left*/
            diskInfo->changed[delPart] = diskInfo->changed[delPart + 1];
            diskInfo->diskBuffer[delPart] = diskInfo->diskBuffer[delPart + 1];
            diskInfo->offsets[delPart] = diskInfo->offsets[delPart + 1];
            diskInfo->storagePartitionTable[delPart] = diskInfo->storagePartitionTable[delPart + 1];
            diskInfo->storageExtendedPointers[delPart] = diskInfo->storageExtendedPointers[delPart + 1];
            delPart++;
         }
      }
      else
      {
         storage_clear_partition(diskInfo->storagePartitionTable[delPart]);
      }
   }
   else
   {
      /* do nothing */
   }
   DBUG_RETURN(0);
}

/**
 ******************************************************************
 * @brief This function adds the new partition information into 
 * partition table entry(MBR/EBR) in diskInfo structure.
 *
 * @param[in]  newPart - new parition info(
               start sector, end sector)
 * @param[in]  newPartIndex - new parition number
 * @param[in]  defaultSys - parition type        
 *
 * @param[out] diskInfo - disk's all partitions information
               is stored in this structure.
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t storage_add_partition(const XStorePartitionInfo * newPart, 
                              int32_t newPartIndex, 
                              uint8_t defaultSys, 
                              storageDiskInfo * diskInfo)
{
   struct partition_record * p = diskInfo->storagePartitionTable[newPartIndex];
   
   /*note:  q is pointing to EXTENDED partition present in Primary Partition Table(MBR).
            It tells the start and end sectors of Extended partition. 
            Each logical partition should exists within this boundary*/
            
   struct partition_record * q = diskInfo->storagePartitionTable[diskInfo->extendedIndex];
   uint32_t iter, first[MAX_PARTITIONS], last[MAX_PARTITIONS], start, stop = 0U, limit;
   uint32_t u32startSector = 0U, u32numSectors = 0U;

   DBUG_ENTER("storage_add_partition");

   for (iter = 0U ; iter < (uint32_t)MAX_PARTITIONS ; iter++)
   {
      first[iter] = 0U;
      last[iter] = 0U;
   }
   u32startSector = xint64_t_low(&(newPart->startSector));
   u32numSectors = xint64_t_low(&(newPart->numSectors));

   if (p->partition_type > 0U)
   {
      DBUG_PRINT("storage_add_partition", ("partition %d already defined", newPartIndex + 1));
      DBUG_RETURN(-1);
   }

   storage_check_partition_boundaries(diskInfo, first, last);

   if (newPartIndex < 4)
   {
      start = diskInfo->sectors; /* = sector_offsets = 63 */
      limit = ( diskInfo->heads * diskInfo->sectors * diskInfo->cylinders )- 1U; /*End sect of disk*/
      if (diskInfo->extendedOffset > 0U)
      {
         first[diskInfo->extendedIndex] = diskInfo->extendedOffset;
         last[diskInfo->extendedIndex] = ( q->first_sector_LBA + q->num_sectors ) - 1U;
      }
   }
   else
   {
      /*diskInfo->extendedOffset is start of EXTENDED/1stLogical partition*/
      start = diskInfo->extendedOffset + diskInfo->sectors;

      /*q is EXTENDED partition from Primary Part Table(MBR)*/
      limit = ( q->first_sector_LBA + q->num_sectors ) - 1U;/*End sector of extended partition*/
   }

   for (iter = 0U ; iter < (uint32_t)diskInfo->partitions ; iter++)
   {
      if (start == diskInfo->offsets[iter])
      {
         start += diskInfo->sectors;
      }
      if ((start >= first[iter]) && (start <= last[iter]))
      {
         if (newPartIndex < 4)
         {
            start = last[iter] + 1U;
         }
         else
         {
            start = last[iter] + diskInfo->sectors;
         }
      }
   }

   if (start > limit)
   {
      DBUG_PRINT("storage_add_partition", ("no more space"));
      DBUG_RETURN(-1);
   }

   if ((u32startSector < (start + (newPartIndex > 4))) || (u32startSector > limit))
   {
      DBUG_PRINT("storage_add_partition", ("new partition does not exist entirely within unused space"));
      set_errno(ENOSPC);
      DBUG_RETURN(-1);
   }
   start = u32startSector;

   if (newPartIndex > 4)
   {
      /*Start sector of EBR of new logical partition*/
      diskInfo->offsets[newPartIndex] = start - diskInfo->sectors;
   }

   for (iter = 0U ; iter < (uint32_t)diskInfo->partitions ; iter++)
   {
      if ((start < diskInfo->offsets[iter]) && (limit >= diskInfo->offsets[iter]))
      {
         limit = diskInfo->offsets[iter] - 1U;
      }
      if ((start < first[iter]) && (limit >= first[iter]))
      {
         limit = first[iter] - 1U;
      }
   }

   if (((u32startSector + u32numSectors -1U) < start) || ((u32startSector + u32numSectors- 1U) > limit))
   {
      DBUG_PRINT("storage_add_partition", ("new partition does not exist entirely within unused space"));
      set_errno(ENOSPC);
      DBUG_RETURN(-1);
   }

   stop = u32startSector + u32numSectors;

   /*If a logical partition is to be added
      1) add this logical parition information into 1st entry of its EBR(SPT),
      2) add this (current) logical partition EBR adrress into previous logical partition's EBR
         2nd entry i.e storageExtendedPointers of previous partition*/

   
   /*1) If primary partition needed to be added (0-2), below storage_set_partition is called 
        and after that function returns.
     2) If a new Extended partiton (or 1st logical partition) needed to be added(part 3),
        a) then current function is called with EXTENDED partition type, 
             in which below storage_set_partition is called for newPartIndex 3,
             then if(EXTENDED) is executed - which prepares environment for 1st logical partition(i.e part 4)
                and function returns.
        b) then current function is called again for 1st logical partition (i.e part 4),
             in which storage_set_partition is called and exited after it.
             (note: storage_set_partition() inside "if (newPartIndex > 4)" condition is not executed now
              as this is the 1st logical partition)
     3) If 2nd or more logical partition is needed to be added, logical partition is added with 
        storage_set_partition() and then again storage_set_partition() is called 
        to add current logical partition EBR information into 2nd entry (i.e SEP) of previous logical partition.*/
   
   /*Add partition inforamtion into partition table entry*/
   storage_set_partition(newPartIndex, p, start, stop, defaultSys, diskInfo->offsets[newPartIndex], diskInfo);

   if (defaultSys == (uint8_t)EXTENDED)
   {
      /*If EXTENDED partition, prepare environment(structures) for 1st logical partition.*/
      diskInfo->extendedIndex = newPartIndex;
      diskInfo->extendedOffset = start;
      diskInfo->offsets[4] = start;
      diskInfo->storageExtendedPointers[newPartIndex] = p;
      diskInfo->diskBuffer[4] = (char *)STORAGE_MALLOC((size_t)SECTOR_SIZE);
      if (diskInfo->diskBuffer[4] == NULL)
      {
         DBUG_PRINT("storage_add_partition", ("malloc() failed"));
         DBUG_RETURN(-1);
      }
      DBUG_PRINT_MEM("storage_add_partition", diskInfo->diskBuffer[4]);
      memset(diskInfo->diskBuffer[4], 0, (size_t)SECTOR_SIZE);
      diskInfo->storagePartitionTable[4] = storage_offset(diskInfo->diskBuffer[4], 0U);
      diskInfo->storageExtendedPointers[4] = diskInfo->storagePartitionTable[4] + 1;
      diskInfo->changed[4] = 1;
      diskInfo->partitions = 5;
   }
   else
   {
      if (newPartIndex > 4)         /*if more than one logical partition exists */
      {

        /*add current logical partition EBR addrress into, previous logical partition
          2nd entry i.e storageExtendedPointers(SEP) of previous logical partition*/
         storage_set_partition(newPartIndex - 1, 
                              diskInfo->storageExtendedPointers[newPartIndex - 1], 
                              start, stop, defaultSys, diskInfo->offsets[newPartIndex], diskInfo);
      }
   }

   DBUG_RETURN(0);
}

/**
 ******************************************************************
 * @brief This function decides whether to add new partition as 
 *  primary or logical partition and to add with whcih partition number.
 * Then it calls storage_add_partition() to add new partition into the table.
 *
 * @param[in]  newPart - new parition info
               partition type, start sector, end sector.
 * @param[out] diskInfo - disk's all partitions information
               is stored in this structure.
 *
 * @see storage_add_partition()
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t storage_new_partition(XStorePartitionInfo * newPart, storageDiskInfo * diskInfo)
{
   int32_t ret, firstPrimaryUnused = -1, newPartIndex = 0;
   uint32_t iter, freePrimary = 0U;

   DBUG_ENTER("storage_new_partition");
   
   /*firstPrimaryUnused  - First free (primary) partiiton
     freePrimary         - Number of avialable free (primary) partitions */
   for (iter = 0U ; iter < 4U ; iter++)
   {
      if ((diskInfo->storagePartitionTable[iter] != NULL) && (diskInfo->storagePartitionTable[iter]->partition_type == 0U))
      {
         if (firstPrimaryUnused == -1)
         {
            /* first primary partition unused */
            firstPrimaryUnused = (int32_t)iter;
         }
         freePrimary++;
      }
   }
   
   /*Client can't decide whether he wants to create EXTENDED partition or primary partition.
     This is decided by storage helper based on avialability.
     If more than one free primary partitions are exist,
        then Storage Helper(below code) adds new partition as primary.
     If only one free primary partition exists,
        then Storage Helper makes it as EXTENDED and adds new partition as logical partition.
     If no free primary partition exists and already a logical partition exists,
        then Storage Helper adds new partition as logical partition*/

   if (freePrimary == 0U) /*We can't add primary because already 4 partitions are present,
                            check if one of the partitions is an extended partition */
   {
      if (diskInfo->extendedOffset > 0U) /* We already have an extended & logical partition(s)*/
      {
         /* add logical partition */
         
         DBUG_PRINT("storage_new_partition", ("freePrimary = %d, add logical", freePrimary));
         /*"diskInfo->storagePartitionTable[4]->sys_ind", This check is true 
                            if we already have one(or more) logical partition.
           "(diskInfo->partitions > 5)", This check is true if we already
                            have more than two logical partion.*/
                            
         /*We already have one or more logical partitions and want to add new partition
           as a logical partition. For adding first logical partition, we will hit 
           below if else condition
           else if ((freePrimary == 1U) && (diskInfo->extendedOffset == 0U))*/
                            
         if ((diskInfo->partitions > 5) || (diskInfo->storagePartitionTable[4]->partition_type > 0U)) 
         {
            diskInfo->diskBuffer[diskInfo->partitions] = (char *)STORAGE_MALLOC((size_t)SECTOR_SIZE);
            if (diskInfo->diskBuffer[diskInfo->partitions] == NULL)
            {
               DBUG_PRINT("storage_new_partition", ("malloc() failed"));
               DBUG_RETURN(-1);
            }
            DBUG_PRINT_MEM("storage_new_partition", diskInfo->diskBuffer[diskInfo->partitions]);

            /*Allocate temporary buffer for new EBR. Latest its contents are copied to on-disk EBR.*/
            memset(diskInfo->diskBuffer[diskInfo->partitions], 0, (size_t)SECTOR_SIZE);
            diskInfo->storagePartitionTable[diskInfo->partitions] = storage_offset(diskInfo->diskBuffer[diskInfo->partitions], 0U);
            diskInfo->storageExtendedPointers[diskInfo->partitions] = diskInfo->storagePartitionTable[diskInfo->partitions] + 1;
            diskInfo->offsets[diskInfo->partitions] = 0U;
            
            diskInfo->partitions++;
         }

         /*diskInfo->partitions tells num of part. As index starts from 0, call to storage_add_partition
           for logical partition should be (diskInfo->partitions - 1)*/
         newPartIndex = diskInfo->partitions - 1; 

         ret = storage_add_partition(newPart, newPartIndex, newPart->type, diskInfo); 
         if (ret < 0)
         {
            DBUG_PRINT("storage_new_partition", ("storage_add_partition() failed"));
            DBUG_RETURN(-1);
         }
      }
      else
      {
         /* !!! should never happened */
         DBUG_PRINT("storage_new_partition", \
                   ("freePrimary = %d and extendedOffset = %d, you must delete some partition...", \
                    freePrimary, diskInfo->extendedOffset));
         /* must remove the last primary partition */
         ret = storage_delete_partition(3, diskInfo);
         if (ret < 0)
         {
            DBUG_PRINT("storage_new_partition", ("storage_delete_partition() failed"));
            DBUG_RETURN(-1);
         }
         /* add extended then logical partition */
         /* to do this */
      }
   }
   else if ((freePrimary == 1U) && (diskInfo->extendedOffset == 0U))
      /*MBR, till now,doesn't have extended partition and there is only one free partition
        entry available in MBR. Make this as an extended partition, and later on add
        all logical partitions to this partition. */
   {
      /* add extended partition */
      newPartIndex = firstPrimaryUnused;
      ret = storage_add_partition(newPart, newPartIndex, (uint8_t)EXTENDED, diskInfo);
      if (ret < 0)
      {
         DBUG_PRINT("storage_new_partition", ("storage_add_partition() failed"));
         DBUG_RETURN(-1);
      }

      /* add logical partition*/
      newPartIndex = diskInfo->partitions - 1;

      /*add new parition as first logical partition*/
      ret = storage_add_partition(newPart, newPartIndex, newPart->type, diskInfo);
      if (ret < 0)
      {
         DBUG_PRINT("storage_new_partition", ("storage_add_partition() failed"));
         DBUG_RETURN(-1);
      }
   }
   else
   {
      /* add primary partition */
      newPartIndex = firstPrimaryUnused;
      ret = storage_add_partition(newPart, newPartIndex, newPart->type, diskInfo);
      if (ret < 0)
      {
         DBUG_PRINT("storage_new_partition", ("storage_add_partition() failed"));
         DBUG_RETURN(-1);
      }
   }

   strncpy(newPart->device.name, diskInfo->deviceName, strlen(diskInfo->deviceName) + 1U);

#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
   /* MMC block partitiom name allocated like this mmcblk0pX or mmcblock0pX */
   if(strstr(diskInfo->deviceName,"mmc"))
   {
      sprintf(newPart->device.name + strlen(diskInfo->deviceName), "p%d%c", (int)(newPartIndex + 1), '\0');
   }
   else
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */
   {
      sprintf(newPart->device.name + strlen(diskInfo->deviceName), "%d%c", (int)(newPartIndex + 1), '\0'); /* MISRA happy : casted newPartIndex to int */
   }
   newPart->device.length = (uint32_t)strlen(newPart->device.name) + 1U;

   DBUG_RETURN(0);
}

/**
 ******************************************************************
 * @brief Write MBR/EBR from temporary (RAM) buffer associated with 
 * the partition into on-disk MBR/EBR. It also calls kernel to re-read 
 * partition table
 *
 * @param[in] diskInfo - disk's all partitions information
               is stored in this structure.
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t storage_write_table(storageDiskInfo * diskInfo)
{
   uint32_t iter, flagWrite = 0U;
   int32_t ret;
   uint32_t ui32ret;

   DBUG_ENTER("storage_write_table");

   diskInfo->fd = open(diskInfo->deviceName, O_RDWR);
   if (diskInfo->fd < 0)
   {
      DBUG_PRINT("storage_write_table", ("open() failed, errno = %d", errno));
      DBUG_RETURN(-1);
   }

   DBUG_PRINT("storage_write_table", ("open() deviceName[%s]", diskInfo->deviceName));

   diskInfo->changed[3] = diskInfo->changed[0] || diskInfo->changed[1] || diskInfo->changed[2] || diskInfo->changed[3];
   for (iter = 3U ; iter < (uint32_t)diskInfo->partitions ; iter++)
   {
      if (diskInfo->changed[iter] > 0)
      {
         flagWrite = 1U;
         *storage_table_check(diskInfo->diskBuffer[iter]) = PART_TABLE_FLAG;
         /* should use llseek or xseek */
         ret = lseek(diskInfo->fd, (off_t)diskInfo->offsets[iter] * SECTOR_SIZE, SEEK_SET);
         if (ret < 0)
         {
            DBUG_PRINT("storage_write_table", ("lseek() failed"));
            close(diskInfo->fd);
            DBUG_RETURN(-1);
         }

#ifdef IS_BIG_ENDIAN
         {
            uint8_t cnt;
            uint8_t MaxPartcnt;     
            MaxPartcnt = ( ( iter  == 3 ) ? (MBR_SECTOR_MAX_PART_TABLE) : ( EXTENDED_SECTOR_MAX_PART_TABLE ) );
            for ( cnt =0; cnt < MaxPartcnt; cnt++ )
            {

               *( storage_start_sector_offset(diskInfo->diskBuffer[iter], cnt) ) =
                  LE_TO_BE_32( storage_start_sector_offset(diskInfo->diskBuffer[iter], cnt) );

               *( storage_numofsector_offset(diskInfo->diskBuffer[iter], cnt) ) =
                  LE_TO_BE_32( storage_numofsector_offset(diskInfo->diskBuffer[iter], cnt) );
            }
         }
#endif 

         ret = write(diskInfo->fd, diskInfo->diskBuffer[iter], (size_t)SECTOR_SIZE);
         if (ret != SECTOR_SIZE)
         {
            DBUG_PRINT("storage_write_table", ("write() failed"));
            close(diskInfo->fd);
            DBUG_RETURN(-1);
         }
      }
   }

#if defined (_STORAGE_LINUX_STB)
   if (flagWrite)
   {
      sync();
      ui32ret= sleep(2U);
      ret = ioctl( diskInfo->fd, BLKRRPART);
      if (ret != 0)
      {
         DBUG_PRINT("storage_write_table", ("ioctl() for BLKRRPART failed"));
         close(diskInfo->fd);
         DBUG_RETURN(-1);
      }
      close(diskInfo->fd);
      DBUG_PRINT("storage_write_table", ("sync() called..."));

      sync();
      ui32ret= sleep(4U);
      DBUG_PRINT("storage_write_table", ("sync() finished..."));
   }
#endif

   DBUG_RETURN(0);
}
#endif

#if defined (_STORAGE_LINUX)
/**
***********************************************************************************
* @brief This function formats the partition with ext2 when the 
* partition doesn't contain ext2 or ext3 data structures and one of them
* is expected by client as partition type. This is a design decision.
*
* This is implemented for UPC(EXTFS_ON_FLASH). 
* Here there will be no MBR in the flash.
* When flash is not formatted with ext2/3, it doesn't contain ext2/3 data structures.
* During partition enumeration, we read the flash for ext2/3 data structe, and as no
* data structure present, we return partition type as ext2(default). Immediately
* after this when client calls tune2fs, this will fail. So in order to avoid this situation,
* we format this with ext2 and set partition type as ext2.
*
*
* @param[in] dev_name - which is a partition name
* @return  0 on format success, or -1 on error 
*************************************************************************************
*/
int32_t storage_format_with_ext2(char *dev_name)
{
    char * cmd[CMD_ARGS_NB] = {(void *)0};
    int32_t  ret, iter;

    DBUG_ENTER("storage_format_with_ext2");
    
    DBUG_PRINT("storage_format_with_ext2", ("(partition or device) name = %s", dev_name));    
	
    for (iter = 0 ; iter < CMD_ARGS_NB ; iter++)
    {
       cmd[iter] = (char *)0;
    }    
	/*cmd[0] will be filled inside storage_find_and_execute_utility() below */
    cmd[1]   = "mke2fs";
    cmd[2]   = dev_name;
    cmd[3] = "-b";
    cmd[4] = "1024";
    
    ret = storage_find_and_execute_utility(cmd);
    if(ret == 0) 
    {
        DBUG_PRINT("storage_format_with_ext2", (" format with ext2 on %s is success.",dev_name));
        DBUG_RETURN(0);
    }
    else
    {
        DBUG_PRINT("storage_format_with_ext2", ("format with ext2 on %s failed.",dev_name));
        DBUG_RETURN(-1);
    }
}
/**
***********************************************************************
* @brief Read the EXT filesystem superblock on given partition to detect if it is EXT2/3/4 filesystem 
* and return filesystem type.
*
* @param[in] dev_name - which is a partition name
* @return  EXT2/3/4 or invalid EXT filesystem, or -1 on error 
*************************************************************************
*/
int32_t storage_get_extfs_type(const char *dev_name)
{
    int32_t fd = 0;
    storage_ext_sb *buf;
    int32_t fstype = STORAGE_FS_NON_EXT;

    DBUG_ENTER("storage_get_extfs_type");
    /*open the partition*/
    fd = open(dev_name, O_RDONLY);
    if(fd < 0)
    {
        DBUG_PRINT("storage_get_extfs_type", ("Error opening %s, errno = %d", dev_name, errno));
        DBUG_RETURN(-1);
    }

    buf = sh_valloc(sizeof(storage_ext_sb));
    if(!buf)
    {
        DBUG_PRINT("storage_get_extfs_type", ("Error allocating memory. errno = %d",errno));
        close(fd);
        DBUG_RETURN(-1);
    }

    /*lseek to Superblock location*/
    lseek(fd, 1024, SEEK_SET);

    /*read the filesystem  superblock to EXT superblock structure*/
    if(read(fd, buf, sizeof(*buf)) < 0)
    {
        DBUG_PRINT("storage_get_extfs_type", ("Read error, errno = %d", errno));
        close(fd);
        sh_free(buf);
        DBUG_RETURN(-1);
    }
    
    /*parse magic number and journal flags*/
    if(buf->magic == STORAGE_EXT_SB_MAGIC)
    {
		if((buf->feature_incompat & (unsigned long)STORAGE_EXT_FEATURE_INCOMPAT)
            || (buf->feature_ro & (unsigned long)STORAGE_EXT_FEATURE_RO))
		{
			fstype = STORAGE_FS_EXT4;
		}
        else if(buf->feature & (unsigned long)STORAGE_EXT_HAS_JOURNAL)
        {
            fstype = STORAGE_FS_EXT3;
        }
        else
        {
            fstype = STORAGE_FS_EXT2;
        }
    }

    DBUG_PRINT("storage_get_extfs_type", ("fstype = %d", fstype));

    close(fd);
    sh_free(buf);
    return fstype;
}
#endif

/**
 ******************************************************************
 * @brief Update partition information of the device.
 * Read from MBR and add into global list associated with the device.
 *
 * @param[in] devInfoElem - device information of the device 
              to which partition info needed to be added.
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t storage_partitions_management_update( const XStoreDeviceInfo * devInfoElem)
{
#if defined (_STORAGE_LINUX) || defined (_STORAGE_WIN32)
   int32_t ret;
   uint32_t iter;
   listXStoreDeviceInfo * devListElem = NULL;
   storageDiskInfo * diskInfo = NULL;
#endif
   XStorePartitionInfo * pXStorePartitionInfo = NULL;

   DBUG_ENTER("storage_partitions_management_update");

   DBUG_PRINT("storage_partitions_management_update", ("Device[%s] Type[0x%X] Features[0x%X]",
            devInfoElem->device.name, devInfoElem->deviceType, devInfoElem->features));

  /* For Not Partitionable storage devices, add device info as partition info. 
     Partition info is dummy for them.*/
   if ((devInfoElem->features & XSTORE_DEVICE_NOT_PARTITIONABLE) == XSTORE_DEVICE_NOT_PARTITIONABLE)
   {
      pXStorePartitionInfo = (XStorePartitionInfo *)STORAGE_MALLOC(sizeof(XStorePartitionInfo));
      if (pXStorePartitionInfo == NULL)
      {
         DBUG_PRINT("storage_partitions_management_update", ("malloc() failed, errno = %d", errno));
         set_errno(ENOMEM);
         DBUG_RETURN(-1);
      }
      DBUG_PRINT_MEM("storage_partitions_management_update", pXStorePartitionInfo);
      memset(pXStorePartitionInfo, 0, sizeof(XStorePartitionInfo));

      pXStorePartitionInfo->device.name = (char *)STORAGE_MALLOC((size_t)devInfoElem->device.length);
      if (pXStorePartitionInfo->device.name == NULL)
      {
         DBUG_PRINT("storage_partitions_management_update", ("malloc() failed, errno = %d", errno));

         STORAGE_FREE  (pXStorePartitionInfo); 
         pXStorePartitionInfo = NULL;
         /*errno = ENOMEM;*/
         set_errno(ENOMEM);
         DBUG_RETURN(-1);
      }
      DBUG_PRINT_MEM("storage_partitions_management_update", pXStorePartitionInfo->device.name);
      memset(pXStorePartitionInfo->device.name, 0, (size_t)devInfoElem->device.length);
      strncpy(pXStorePartitionInfo->device.name, devInfoElem->device.name, (size_t)devInfoElem->device.length);
      pXStorePartitionInfo->device.length = devInfoElem->device.length;

      pXStorePartitionInfo->startSector = i64zero;
      pXStorePartitionInfo->numSectors = devInfoElem->sectorCount;

      switch (devInfoElem->deviceType)
      {
         case XSTORE_STORAGE_TYPE_FLASH:
         {
#if defined (_STORAGE_BSD) || defined (_STORAGE_CROSSNT) || defined (_STORAGE_WIN32) 
            pXStorePartitionInfo->type = XSTORE_FS_MHFFS;
#elif defined (_STORAGE_LINUX_FLASH) || defined(_STORAGE_SD_MMC_DEVICE_SUPPORTED)
#if defined(_STORAGE_SD_MMC_DEVICE_SUPPORTED) && defined(_STORAGE_NON_MBR_MMC_DEVICE_NAME) && defined(_STORAGE_NON_MBR_MMC_PARTITION_NAME)
            if(strstr(pXStorePartitionInfo->device.name,"/dev/mmc"))
            {
                ret = storage_non_mbr_partition_info_update(pXStorePartitionInfo);
                if(ret < 0)
                {
                    DBUG_PRINT("ERROR: storage_partitions_management_update", \
                        ("ERROR: storage_non_mbr_partition_info_update failed.")); 
                    STORAGE_FREE  (pXStorePartitionInfo->device.name);
                    STORAGE_FREE  (pXStorePartitionInfo); 
                    pXStorePartitionInfo = NULL;                        
                    DBUG_RETURN(-1);
                }

                DBUG_PRINT("storage_partitions_management_update", \
                       ("MMC flash partition[%s] Type[0x%02X] Features[0x%X]",
                       pXStorePartitionInfo->device.name,pXStorePartitionInfo->type,
                       pXStorePartitionInfo->features)); 
            }
            else
#endif /*_STORAGE_SD_MMC_DEVICE_SUPPORTED && _STORAGE_NON_MBR_MMC_DEVICE_NAME && _STORAGE_NON_MBR_MMC_PARTITION_NAME */
            {
#if defined (_STORAGE_YAFFS_ON_FLASH) || defined (_STORAGE_LINUX_FLASH_FS_YAFFS)  
                pXStorePartitionInfo->type = XSTORE_FS_YAFFS;
#elif defined (_STORAGE_UBIFS_ON_FLASH) || defined (_STORAGE_LINUX_FLASH_FS_UBIFS)  
                pXStorePartitionInfo->type = XSTORE_FS_UBIFS; 
#elif defined (_STORAGE_EXTFS_ON_FLASH) || defined (_STORAGE_LINUX_FLASH_FS_EXT) || defined(_STORAGE_SD_MMC_DEVICE_SUPPORTED)
                pXStorePartitionInfo->type = XSTORE_FS_EXT_GENERIC;
                pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_CHECKABLE;
                pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_ALT_SUPERBLOCK;			
                ret = storage_get_extfs_type(devInfoElem->device.name);
                if(ret == STORAGE_FS_EXT4)
                {
                    DBUG_PRINT("storage_partitions_management_update", \
                        ("storage_get_extfs_type returned STORAGE_FS_EXT4 as partition type"));            
                    pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_EXT4;                        
                }			
                else if(ret == STORAGE_FS_EXT3)
                {
                    DBUG_PRINT("storage_partitions_management_update", \
                        ("storage_get_extfs_type returned STORAGE_FS_EXT3 as partition type"));            
                    pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_EXT3;                        
                }
                else if(ret == STORAGE_FS_EXT2)
                {
                    DBUG_PRINT("storage_partitions_management_update", \
                        ("storage_get_extfs_type returned STORAGE_FS_EXT2 as partition type"));                                 
                }            
                else if(ret == STORAGE_FS_NON_EXT)
                {
                    DBUG_PRINT("storage_partitions_management_update", \
                        ("storage_get_extfs_type returned STORAGE_FS_NON_EXT as partition type"));            
                
/* 
 * Commented the below EXT2 format fix as per PDM suggestion as part of WP3290
 * This means that client attempts to mount will fail (due to the corrupt superblock), 
 * and PDM will be able to decide itself whether to try recovery operations or re-format the partition.
 */
#if 0
                    ret = storage_format_with_ext2(devInfoElem->device.name);
                    {
                        if(ret == 0)
                        {
                            DBUG_PRINT("storage_partitions_management_update", \
                                ("storage_format_with_ext2 successfully formated the partition with ext2 \n"  \
                                "Returning EXT2 as partition type."));                    
                        }
                        else
                        {
                            DBUG_PRINT("ERROR: storage_partitions_management_update", \
                                ("ERROR: storage_format_with_ext2 failed.")); 
                            STORAGE_FREE  (pXStorePartitionInfo->device.name);
                            STORAGE_FREE  (pXStorePartitionInfo); 
                            pXStorePartitionInfo = NULL;                        
                            DBUG_RETURN(-1);
                        }
                    }
#endif /* #if 0 */
                }
                else
                {
                    DBUG_PRINT("ERROR: storage_partitions_management_update", \
                        ("ERROR: storage_get_extfs_type failed.")); 
                    STORAGE_FREE  (pXStorePartitionInfo->device.name);
                    STORAGE_FREE  (pXStorePartitionInfo); 
                    pXStorePartitionInfo = NULL;                
                    DBUG_RETURN(-1);
                } 
#else
                pXStorePartitionInfo->type = XSTORE_FS_JFFS2;
#endif
            DBUG_PRINT("storage_partitions_management_update", \
                       ("Flash device partition[%s] Type[0x%02X] Features[0x%X]",
                       pXStorePartitionInfo->device.name,pXStorePartitionInfo->type,
                       pXStorePartitionInfo->features)); 
            }
#else
            pXStorePartitionInfo->type = XSTORE_FS_UNUSED;

            DBUG_PRINT("storage_partitions_management_update", \
                       ("flash partition[%s] Type[0x%02X] Features[0x%X]",
                       pXStorePartitionInfo->device.name,pXStorePartitionInfo->type,
                       pXStorePartitionInfo->features)); 
#endif
         }
         break;
         case XSTORE_STORAGE_TYPE_NVRAM:
            pXStorePartitionInfo->type = XSTORE_FS_MHNVRAMFS;
            break;
         default:
            pXStorePartitionInfo->type = XSTORE_FS_UNUSED;
			break;
      }

      myListXStoreDeviceInfo = listXStorePartitonInfo_insert_end(myListXStoreDeviceInfo, \
                                                                 devInfoElem, pXStorePartitionInfo);
      if(!myListXStoreDeviceInfo ){
         DBUG_PRINT("storage_partitions_management_update", \
            ("listXStorePartitonInfo_insert_end failed(returned NULL)"));
         STORAGE_FREE  (pXStorePartitionInfo->device.name);
         STORAGE_FREE  (pXStorePartitionInfo); 
         pXStorePartitionInfo = NULL;        
         set_errno(ENOMEM);
         DBUG_RETURN(-1);
      }      
   }
#if defined (_STORAGE_LINUX) || defined (_STORAGE_WIN32)
   else
   {
      if ((devInfoElem->deviceType == XSTORE_STORAGE_TYPE_MASS_STORAGE)
#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
          || (devInfoElem->deviceType == XSTORE_STORAGE_TYPE_FLASH)
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */
          )
      {
         for (devListElem = myListXStoreDeviceInfo ; \
               (devListElem != NULL) && (devListElem->deviceElem != devInfoElem) ; \
               devListElem = devListElem->devNext)
         {
            /* do nothing*/
         }

         diskInfo = (storageDiskInfo *)STORAGE_MALLOC(sizeof(storageDiskInfo));
         if (diskInfo == NULL)
         {
            DBUG_PRINT("storage_partitions_management_update", ("malloc() failed, errno = %d", errno));
            set_errno(ENOMEM);
            DBUG_RETURN(-1);
         }
         DBUG_PRINT_MEM("storage_partitions_management_update", diskInfo);
         memset(diskInfo, 0, sizeof(storageDiskInfo));
         devListElem->storageDiskInfoPerDevice = diskInfo;

#if 0 
         strncpy(diskInfo->deviceName, devInfoElem->device.name, (size_t)devInfoElem->device.length);
         /*diskInfo->deviceName[devInfoElem->device.length + 1] = 0;*/ /* MISRA happy */ 
#else
         xstrlcpy(diskInfo->deviceName,devInfoElem->device.name, devInfoElem->device.length);
#endif

         /*Add all partitions information by reading on-disk MBR/EBR*/
         ret = storage_disk_partitions_read(diskInfo);
         if (ret < 0)
         {
            DBUG_PRINT("storage_partitions_management_update", ("storage_disk_partitions_read() failed"));
            DBUG_RETURN(-1);
         }

         /*Copy partition info from diskInfo into pXStorePartitionInfo structure*/
         for (iter = 0U ; iter < ((uint32_t)diskInfo->partitions) ; iter++)
         {
            if ((diskInfo->storagePartitionTable[iter]->partition_type > 0U) && 
                (diskInfo->storagePartitionTable[iter]->partition_type != (unsigned char)EXTENDED))
            {
               pXStorePartitionInfo = (XStorePartitionInfo *)STORAGE_MALLOC(sizeof(XStorePartitionInfo));
               if (pXStorePartitionInfo == NULL)
               {
                  DBUG_PRINT("storage_partitions_management_update", ("malloc() failed, errno = %d", errno));
                  set_errno(ENOMEM);
                  DBUG_RETURN(-1);
               }
               DBUG_PRINT_MEM("storage_partitions_management_update", pXStorePartitionInfo);
               memset(pXStorePartitionInfo, 0, sizeof(XStorePartitionInfo));

               /* copy the startSector */
               /* warning : partition fieds (start_sect, nr_sects) are unsigned 32-bit integer */
               /*           they should be convert in signed 64-bit integer                    */
               pXStorePartitionInfo->startSector = i32_to_xint64_t(0,  \

               storage_calculate_disk_params(iter, diskInfo));
               /* copy the numSectors */
               pXStorePartitionInfo->numSectors = i32_to_xint64_t(0, diskInfo->storagePartitionTable[iter]->num_sectors);
               /* copy the partition type */
               pXStorePartitionInfo->type = (uint8_t)diskInfo->storagePartitionTable[iter]->partition_type;
               /* copy the partition name and length */
               if ((iter + 1U) < 10U)
               {
                  pXStorePartitionInfo->device.length = devInfoElem->device.length + 1U;
               }
               else
               {
                  pXStorePartitionInfo->device.length = devInfoElem->device.length + 2U;
               }

#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
               /* 
                * Increase of device name length by 1 for 'p' character, since mmc block partitiom name 
                * allocated like this mmcblk0pX or mmcblock0pX
                */
               if(devInfoElem->deviceType == XSTORE_STORAGE_TYPE_FLASH)
               {
                  pXStorePartitionInfo->device.length +=1U;
               }
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */

               pXStorePartitionInfo->device.name = (char *)STORAGE_MALLOC((size_t)pXStorePartitionInfo->device.length);
               if (pXStorePartitionInfo->device.name == NULL)
               {
                  DBUG_PRINT("storage_partitions_management_update", ("malloc() failed, errno = %d", errno));
                  set_errno(ENOMEM);
                  STORAGE_FREE  (pXStorePartitionInfo);
                  pXStorePartitionInfo = NULL;
                  DBUG_RETURN(-1);
               }
               DBUG_PRINT_MEM("storage_partitions_management_update", pXStorePartitionInfo->device.name);
               memset(pXStorePartitionInfo->device.name, 0, (size_t)pXStorePartitionInfo->device.length);

#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
               /* MMC block partitiom name allocated like this mmcblk0pX or mmcblock0pX */
               if(devInfoElem->deviceType == XSTORE_STORAGE_TYPE_FLASH)
               {
                  sprintf(pXStorePartitionInfo->device.name, "%sp%d", devInfoElem->device.name, iter + 1U);
               }
               else
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */
               {
                  sprintf(pXStorePartitionInfo->device.name, "%s%d", devInfoElem->device.name, iter + 1U);
               }
               
               switch (pXStorePartitionInfo->type)
               {
#if defined (_STORAGE_LINUX)
                  /*In case of EXT2/3/4 filesystems, partition type read from MBR is same(0x83). 
                  So we have to read filesystem superblock present on the partition 
                  to distinguish between EXT2/3/4 filesystems.
                  For EXT based filesystems the partition type is GENERIC_EXT.
                  The features flag tells whether the filesystem is EXT2/EXT3/4.*/
                  case XSTORE_FS_EXT_GENERIC:
                      pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_CHECKABLE;
                      pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_ALT_SUPERBLOCK;	
                      ret = storage_get_extfs_type(pXStorePartitionInfo->device.name);
                      if(ret == STORAGE_FS_EXT4)
                      {
                          pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_EXT4;
                      }
					  else 
					  {
    					  if(ret == STORAGE_FS_EXT3)
                          {
                              pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_EXT3;
                          }                     
					  }
                      break;
                  case XSTORE_FS_MHSBFS:
                     pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_CHECKABLE;
                     break;
#endif
#if defined (_STORAGE_WIN32) || defined (_STORAGE_CROSSNT)
                  case XSTORE_FS_MHSBFS:
                     pXStorePartitionInfo->features |= XSTORE_PARTITION_FEATURE_CHECKABLE;
                     break;
#endif
                  default:
                     {
                        /*do nothing */
						break;
                     }  
               }
			   
               DBUG_PRINT("storage_partitions_management_update", ("partition: name = (%s) type = 0x%x features = 0x%x", \
			   	  pXStorePartitionInfo->device.name,pXStorePartitionInfo->type,pXStorePartitionInfo->features));
               myListXStoreDeviceInfo = listXStorePartitonInfo_insert_end(myListXStoreDeviceInfo, 
                                                                          devInfoElem, pXStorePartitionInfo);
               if(!myListXStoreDeviceInfo ){
                  DBUG_PRINT("storage_partitions_management_update", \
                     ("listXStorePartitonInfo_insert_end failed(returned NULL)"));                    
                  STORAGE_FREE  (pXStorePartitionInfo->device.name); 
                  STORAGE_FREE  (pXStorePartitionInfo); 
                  set_errno(ENOMEM);
                  DBUG_RETURN(-1);
                }               
            }
         }
      }
   }
#endif

   DBUG_RETURN(0);
}

