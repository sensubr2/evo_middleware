/*****************************************************************************\
  Copyright (C) 2013  : Cisco Video Technologies India Pvt Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: XdevmanFormat.c : XTV Format exec utility

  ===========================================================================

  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
/* project include files */
#include "xstore.h"
#include "xdebug_ng.h"
#include "xtvdisk.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XDEV);
#define XDEVMAN_DATA_PART_START_SECTOR_NUM	(64)
#define XDEVMAN_DEVICE_NAME_LENGTH (20)
#define XDEVMAN_MAX_LD_SUPPORTED (2)

/* notes:

ATA devices; to use they pretend to have 255 heads, and 63 sectors per track, and sectors of 512 bytes.

This gives rather odd units. These units are "cylinders".

Units:	 "cylinders" of heads * sectors per track * sector size in bytes
						255   * 63				  * 512
		 =				   16065				  * 512
		 = 8225280 bytes

and we must work in these units of cylinders through storage helper. The thing that
will vary when dealing with disks is the number of available cylinders.

for example a 60GB disk may report 7475 cylinders. (61.5Gb)
 "	  " 	  300GB 	   "	   36472	"

and so on.

All partitions must be aligned to lengths of whole cylinders.

Some drives have physical sectors of 4096 bytes but still pretend to have sectors of 512 bytes.
For these drives there is a siginificant performance hit if partitions are not aligned to physical
sectors, i.e. 4096 bytes.

Thus, partitions should be aligned both to lengths of whole cylinders & 4096 bytes. Cylinders are only
aligned to 512 bytes - thus partitions should be aligned to multiples of 8 cylinders (8*512=4096)

Rather awkwardly, the device actually reports the number of available sectors, which, even more
awkwardly, may or may not be a multiple of the size of a cylinder.

Note, the first partition on disk contains the MBR - so first partition is always listed to
start at sector 64. We are only concerned here in this function with the length as it would be,
ignoring this offset of 64 sectors allocated for the MBR, the partitioning code will take into
account this first partition start offset.

So. Our size calculation must round DOWN to the nearest multiple of 8 "cylinders", in terms of sectors.

Also, our drive information is in terms of sectors, so we are not concerned with sector size,
thus our rounding factor is [cylinder size in sectors]*8 = 255*63*8
(not [cylinder size in bytes]*8 = 8225280*8).
*/

#define XDEVMAN_SECTORS_PER_CYLINDER			(128520U) /* 255 heads × 63 sectors * 8*/
#define XDEVMAN_PARTITION_SECTOR_HUNDREDPCNT	(10000U)
#define XDEVMAN_4K_BLOCK_SIZE					(4096) 
#define XDEVMAN_ALIGN_TO_4K_BOUNDARY(X,Y) (Y=((X+(XDEVMAN_4K_BLOCK_SIZE-1))&~(XDEVMAN_4K_BLOCK_SIZE-1)))
	

typedef struct XDEVMAN_FORMAT_PARAMS_
{
	XBOOL	isParititonRequired;	
	XBOOL 	is4KLayoutNeeded;
	XULONG 	dataPartType;
	XULONG  hundredthPercentOfDataPart;
} XDEVMAN_FORMAT_PARAMS;																	

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static int XDEVMAN_DecodeArgs(int argc, char* argv[], XDEVMAN_FORMAT_PARAMS *format_params)
/*!<
\Description: Check and analyze format parameters
  \Parameters: 
      \- argc : 
      \- argv[] : 
      \- is_invisible:out: 0 - visible for Win, 1 - invisible
  \Returns: Type of Volume to format or error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_DecodeArgs); 
	XCHAR partOrDisk;
	int	retStat = XSTATUS_OK;
	XUSHORT parsingArg = 2;
	
	if ( (argc < 3) || ( argc > 6 ) ) 
	{
		printf("\n\nUsage: %s [devicepath] [p/d] [is4k] <data_Part_FS_type> <%%ofdiskforDataPart>\n\n", argv[0]); 
		XERR_CHECK_RAISE(0,retStat, XSTATUS_ERROR);
	}

	partOrDisk = argv[parsingArg][0];

	switch ( partOrDisk )
	{
		case 'P':
		case 'p':
		{
			format_params->isParititonRequired = XTRUE;
		}
		break;

		case 'D':
		case 'd':
		{
			format_params->isParititonRequired = XFALSE;
		}
		break;

		default:
		XERR_CHECK_RAISE(0,retStat, XSTATUS_ERROR);	
	}	
	++parsingArg;

	if ( argv[parsingArg] != XNULL )
	{
		format_params->is4KLayoutNeeded = atoi(argv[parsingArg]);
	}	

	if ( format_params->isParititonRequired )
	{
		++parsingArg;
		if ( argv[parsingArg] != XNULL )
		{
			if ( (strcmp(argv[parsingArg],"EXT2" ) == 0) || (strcmp(argv[parsingArg],"ext2" ) == 0) )
			{
				format_params->dataPartType = XSTORE_FORMAT_EXT_FS_EXT2;
			}
			else if ( (strcmp(argv[parsingArg],"EXT3" ) == 0) || (strcmp(argv[parsingArg],"ext3" ) == 0) )
			{
				format_params->dataPartType = XSTORE_FORMAT_EXT_FS_EXT3;
			}
            		else if ( (strcmp(argv[parsingArg],"EXT4" ) == 0) || (strcmp(argv[parsingArg],"ext4" ) == 0) )
			{
				format_params->dataPartType = XSTORE_FORMAT_EXT_FS_EXT4;
			}
			else
			{
				printf ( "Not supported part type...Should be \"EXT2\" or \"EXT3\" \n" );
				XERR_CHECK_RAISE(0,retStat, XSTATUS_ERROR);
			}
		}	
		else
		{
			XERR_CHECK_RAISE(0,retStat, XSTATUS_ERROR);
		}
		++parsingArg;

		if ( argv[parsingArg] != XNULL )
		{
			format_params->hundredthPercentOfDataPart = atoi(argv[parsingArg]);
		
			if ( (format_params->hundredthPercentOfDataPart == 0) || \
				 ( format_params->hundredthPercentOfDataPart >=10000 ) )
			{
				printf ( "Invalid data part percentage value. Should be between 1 to 9999\n" );
				XERR_CHECK_RAISE(0,retStat, XSTATUS_ERROR);
			}	
		}
		else
		{
			printf ( "No Value given for data part percentage. Should be between 1 to 9999\n" );
			XERR_CHECK_RAISE(0,retStat, XSTATUS_ERROR);
		}
		
		if ( parsingArg == (argc+1) )
		{
			printf ( "Parsed All Arguments\n");
		}
	}
		
	XDEBUG_EXIT_POINT;
	return retStat;
}

int main(int argc, char* argv[])
{
	int idx; 
	XTVFSSTATUS	xtvfsStat = XTVFS_ERROR;
	int PpartInfoBagHandle = -1;
	XDEVMAN_FORMAT_PARAMS format_params = { 0 };
	int 			alignSize;
	XUSHORT partitionIndex; 
	XCHAR logDeviceName[XDEVMAN_MAX_LD_SUPPORTED][XDEVMAN_DEVICE_NAME_LENGTH]={ {0}, };
	XCHAR partName[12] = { 0 };
	DeviceName phyDevice;
	xint64_t	totalNumSectors,extxEndSectorNum;
    xint64_t 	cylinderRoundoff;
    xint64_t 	hundredPercent;
	XLONG numOfSectorsLow = 0,numOfSectorsHigh = 0;
	XStoreDeviceInfo deviceInfo = { 0 };
	XStorePartitionSessionId formatsessionId; 
	XStorePartitionInfo extxPartitionInfo = { 0 },xtvfsPartitionInfo = { 0 };
	XULONG numOfPartitions = 0;
	int retStat = 0;
	XBOOL partitionVisibilty = XTRUE;

	XDEBUG_DEFINE_FUNC(main);

	XDEBUG_LOW_REPORT_0(0u,"-");
	for (idx = 0 ; idx < argc; ++idx) 
	{
		XDEBUG_LOW_REPORT_2(0u,"Command line parameter %d is: %s",idx,argv[idx]);
	}

	retStat = XDEVMAN_DecodeArgs(argc, argv,&format_params);
	XERR_GO(XSTATUS_OK==retStat);

	phyDevice.name = argv[1];
	phyDevice.length = strlen(phyDevice.name);

	deviceInfo.device.name = (char*)partName;

	retStat = xstore_initialise();
	XERR_GO(XSTATUS_OK==retStat); 

	xtvfsStat = XTVFS_InitOnly();
	XERR_GO(XTVFS_SUCCEED == xtvfsStat);

	printf ( "++++++++++Format Started+++++++++++++++++++\n");
	retStat = xstore_get_device_info_by_name(phyDevice,&deviceInfo);
	XERR_GO(XSTATUS_OK==retStat); 
	
	retStat = xstore_get_num_partitions(phyDevice,(uint32_t*)&numOfPartitions);

 	if ( retStat == 0 ) 
	{
		retStat = xstore_start_partition_session(phyDevice,&formatsessionId );
		XDEBUG_LOW_REPORT_1(0U,"Start Partition session stat=%d",retStat);

		extxPartitionInfo.device.name = (char*)partName;
		for ( partitionIndex=0;partitionIndex<numOfPartitions;partitionIndex++ )
		{
			xstore_get_partition_info(phyDevice,partitionIndex,&extxPartitionInfo);
			retStat = xstore_delete_partition(formatsessionId,&extxPartitionInfo );
			XDEBUG_LOW_REPORT_2(0U,"Delete Partition[%d] stat=%d",partitionIndex, retStat);
			XERR_GO(XSTATUS_OK==retStat); 
		}	
		retStat = xstore_finish_partition_session(formatsessionId,(retStat==0)? 
																		XSTORE_PARTITION_SESSION_COMMIT:\
																		XSTORE_PARTITION_SESSION_DISCARD);
		XERR_GO(XSTATUS_OK==retStat); 
	}	

	XDEBUG_LOW_REPORT_1(0U,"Finish Partition session for delete part stat=%d",retStat);
	partitionIndex = 0;
	if(format_params.isParititonRequired == XTRUE )
	{
		if ( retStat == 0 )
		{
			for ( partitionIndex=0;partitionIndex<XDEVMAN_MAX_LD_SUPPORTED;partitionIndex++ )
			{
			
				sprintf ( (char*)logDeviceName[partitionIndex],"%s%d",phyDevice.name,partitionIndex+1);
			}

			extxPartitionInfo.features = XSTORE_PARTITION_FEATURE_CHECKABLE|XSTORE_PARTITION_FEATURE_ALT_SUPERBLOCK;
			extxPartitionInfo.type = XSTORE_FS_EXT_GENERIC;
			xtvfsPartitionInfo.type = XSTORE_FS_XTV;

			partitionIndex = 0;

			hundredPercent = i32_to_xint64_t(0, XDEVMAN_PARTITION_SECTOR_HUNDREDPCNT);
			cylinderRoundoff = i32_to_xint64_t(0, XDEVMAN_SECTORS_PER_CYLINDER);
			totalNumSectors = deviceInfo.sectorCount;
			XDEBUG_LOW_REPORT_2(0U,"Total No Of Sectors Low[%u] High[%u]",
														xint64_t_low(&deviceInfo.sectorCount),
														xint64_t_high(&deviceInfo.sectorCount));
			totalNumSectors = xint64_t_div(&totalNumSectors, &cylinderRoundoff);
			totalNumSectors = xint64_t_mult(&totalNumSectors, &cylinderRoundoff);
			
			/* calculating the amount of sectors we would like */
			extxEndSectorNum = i32_to_xint64_t(0,format_params.hundredthPercentOfDataPart);
			extxEndSectorNum = xint64_t_mult(&totalNumSectors, &extxEndSectorNum);
			extxEndSectorNum = xint64_t_div(&extxEndSectorNum, &hundredPercent);
			
			/* ATA, roundoff to cylinder boundary */
			extxEndSectorNum = xint64_t_div(&extxEndSectorNum, &cylinderRoundoff);
			extxEndSectorNum = xint64_t_mult(&extxEndSectorNum, &cylinderRoundoff);

			extxPartitionInfo.device.name = (char*) logDeviceName[partitionIndex];
			extxPartitionInfo.device.length = strlen((char*)logDeviceName[partitionIndex]);
			extxPartitionInfo.startSector = i32_to_xint64_t(0,XDEVMAN_DATA_PART_START_SECTOR_NUM);
			extxPartitionInfo.numSectors = xint64_t_sub( &extxEndSectorNum,&extxPartitionInfo.startSector);
			
			XDEBUG_LOW_REPORT_2(0U,"EXTx Start Sector Low[%u] High[%u]",
														xint64_t_low(&extxPartitionInfo.startSector),
														xint64_t_high(&extxPartitionInfo.startSector));
			
			XDEBUG_LOW_REPORT_2(0U,"EXTx No Of Sectors Low[%u] High[%u]",
														xint64_t_low(&extxPartitionInfo.numSectors),
														xint64_t_high(&extxPartitionInfo.numSectors));
			++partitionIndex;
			
			xtvfsPartitionInfo.device.name =  (char*) logDeviceName[partitionIndex];
			xtvfsPartitionInfo.device.length = strlen((char*)logDeviceName[partitionIndex]);
			xtvfsPartitionInfo.startSector = xint64_t_add(
														&extxPartitionInfo.startSector,
														&extxPartitionInfo.numSectors);
			
			/*XTVFS Start Sector should be aligned to 4K Boundary */
			XDEVMAN_ALIGN_TO_4K_BOUNDARY(xint64_t_low(&xtvfsPartitionInfo.startSector),numOfSectorsLow);
			XDEVMAN_ALIGN_TO_4K_BOUNDARY(xint64_t_high(&xtvfsPartitionInfo.startSector),numOfSectorsHigh);
			xtvfsPartitionInfo.startSector = i32_to_xint64_t(numOfSectorsHigh,numOfSectorsLow);
			XDEBUG_LOW_REPORT_2(0U,"XTV Start Sector Low[%u] High[%u]",
														xint64_t_low(&xtvfsPartitionInfo.startSector),
														xint64_t_high(&xtvfsPartitionInfo.startSector));
			
			xtvfsPartitionInfo.numSectors = xint64_t_sub( &totalNumSectors,&xtvfsPartitionInfo.startSector);
			XDEBUG_LOW_REPORT_2(0U,"XTV No Of Sectors Low[%u] High[%u]",
														xint64_t_low(&xtvfsPartitionInfo.numSectors),
														xint64_t_high(&xtvfsPartitionInfo.numSectors));
		}	

		if (  retStat == 0 )
		{
			retStat = xstore_start_partition_session(phyDevice,&formatsessionId );
			XDEBUG_LOW_REPORT_1(0U,"Start Partition session stat=%d",retStat);
			XERR_GO(XSTATUS_OK==retStat); 

			retStat = xstore_create_partition( formatsessionId,&extxPartitionInfo);
			XDEBUG_LOW_REPORT_1(0U,"Create EXT Partition stat=%d",retStat);
			XERR_GO(XSTATUS_OK==retStat); 

			retStat = xstore_create_partition( formatsessionId,&xtvfsPartitionInfo);
			XDEBUG_LOW_REPORT_1(0U,"Create XTV Partition stat=%d",retStat);
			XERR_GO(XSTATUS_OK==retStat); 

			retStat = xstore_finish_partition_session(formatsessionId,(retStat==0)? 
																			XSTORE_PARTITION_SESSION_COMMIT:\
																			XSTORE_PARTITION_SESSION_DISCARD);
			XDEBUG_LOW_REPORT_1(0U,"Finish Partition session for create part stat=%d",retStat);
			XERR_GO(XSTATUS_OK==retStat); 
		}	

		if (  retStat == 0 )
		{
			XStoreFSEXTFormat extFormatParams;
			
			extFormatParams.blockSize = XDEVMAN_4K_BLOCK_SIZE;
			extFormatParams.fmtFlags = XSTORE_FORMAT_EXT_FMT_DESTRUCTIVE;
			extFormatParams.fsFlags = format_params.dataPartType;
			retStat = xstore_format_partition(&extxPartitionInfo,(void*)&extFormatParams );
			XDEBUG_LOW_REPORT_1(0U,"Format Partition stat=%d",retStat); 					
		}
		XDEBUG_ASSERT(retStat == XSTATUS_OK);
	}
	else
	{
		sprintf ( (char*)logDeviceName[partitionIndex],"%s",phyDevice.name );
	}
	
	xtvfsStat = XTVFS_CreatePpartInfoBag("A:", &PpartInfoBagHandle);
	XERR_GO(XTVFS_SUCCEED == xtvfsStat);

	if ( format_params.isParititonRequired == XTRUE )
	{
		xtvfsStat = XTVFS_BindInfoSetManageVolumeAsPartition(PpartInfoBagHandle);
		XERR_GO(XTVFS_SUCCEED == xtvfsStat); 
	}	

	if ( format_params.is4KLayoutNeeded == XTRUE )
	{
		xtvfsStat = XTVFS_SetPpartInfoFourKPartitionLayout(PpartInfoBagHandle);
		XERR_GO(XTVFS_SUCCEED == xtvfsStat); 
	}	

	xtvfsStat = XTVFS_Bind (argv[1], (char*)logDeviceName[partitionIndex], "A:", PpartInfoBagHandle);
	XERR_GO(XTVFS_SUCCEED == xtvfsStat); 

	xtvfsStat = XTVFS_FormatEx("A:",PpartInfoBagHandle);
	XERR_GO(XTVFS_SUCCEED == xtvfsStat);

	/*
	 * make XTVFS invisible for PC without loosing the recordings on existing HDD.
	 * When build is not debug_selected or debug.i.e. only in 
	 * release mode set partition visibility to false 
	 */
	xtvfsStat = XTVFS_SetPartitionVisibility("A:",partitionVisibilty);
	XERR_GO(XTVFS_SUCCEED == xtvfsStat); 

	xtvfsStat = XTVFS_DestroyPpartInfoBag(PpartInfoBagHandle);
	XERR_GO(XTVFS_SUCCEED == xtvfsStat); 
	PpartInfoBagHandle = -1;

	if(partitionVisibilty)
	{
		xtvfsStat = 	XTVFS_GetFormattedDiskAlignSize("A:", &alignSize);
		if (!xtvfsStat) 
		{
			if (alignSize == 4096) 
			{
				printf("drive was formatted using 4k bytes per sector layout\n");
			}
			else 
			{
				printf("drive was formatted using 512 bytes per sector layout\n");
			}
		}
		else
		{
			printf("XTVFS_GetFormattedDiskAlignSize stat = %d\n", xtvfsStat);
		}
	}
	
	XDEBUG_EXIT_POINT;
	if ( PpartInfoBagHandle != -1  )
	{
		xtvfsStat = XTVFS_DestroyPpartInfoBag(PpartInfoBagHandle);
	}

	if (xtvfsStat)
	{
		XDEBUG_LOW_REPORT_2(0U,"%s failed, stat = %d\n", argv[0], xtvfsStat);
	}
	printf ( "++++++++++Format Completed+++++++++++++++++++" );
	printf("Stat = 0x%x\n",(xtvfsStat|retStat));
	return (xtvfsStat|retStat);
}

