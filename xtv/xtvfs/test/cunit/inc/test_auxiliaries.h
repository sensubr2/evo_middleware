/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  File: test_auxiliaries.h
  Module: XTVFS testing
  Author: G Herbst
  Description: data structures and function protoypes for functions used
    by various tests.
\*****************************************************************************/

#ifndef H_TEST_AUXILIARIES
#define H_TEST_AUXILIARIES

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "xtvfsapi.h"
/*****************************************************************************\
  \Variables
\*****************************************************************************/
#ifndef NO_DEVICES

#endif //ndef NO_DEVICES

/**********************************************\
DEFINITIONS
\**********************************************/

typedef enum SIZE_UNIT_
{
	E_SIZE_UNIT_UNDEF = 0,
	E_SIZE_UNIT_BYTES,
	E_SIZE_UNIT_BLOCKS,
	E_SIZE_UNIT_CLUSTERS,
	E_SIZE_UNIT_LAST
}SIZE_UNIT;

typedef enum INIT_TYPE_
{
	E_INIT_TYPE_UNDEF = 0,
	E_INIT_TYPE_FULL,
	E_INIT_TYPE_FULL4K,
	E_INIT_TYPE_NO_FORMAT,
	E_INIT_TYPE_NO_FORMAT_NO_MOUNT,
	E_INIT_TYPE_PARTITION,
	E_INIT_TYPE_PARTITION4K,
	E_INIT_TYPE_PARTITION3TB,
	E_INIT_TYPE_PARTITION3TB_FILL,
	E_INIT_TYPE_LAST
}INIT_TYPE;

/* Represents primary stream file size related information. 
All other size related attributes of the file can be derived from these attributes
as defined in XT-T042. */
typedef struct _TSTAUX_STREAM_FILE_SIZE_INFO
{
	XI64			TotalWrittenBytes; /*!< @brief   'Total Written Bytes' as defined in XT-T042 */
	XI64			MinOffset; /*!< @brief   'Min Offset' as defined in XT-T042 */
	unsigned long	DeletedClusters; /*!< @brief 'Deleted Clusters' as defined in XT-T042 */
} TSTAUX_STREAM_FILE_SIZE_INFO;

/**********************************************\
Function Prototypes
\**********************************************/
#ifndef FUSION
/* needed for unit tests */
XTVFSSTATUS TSTAUX_XTVFS_init(void);
#endif 

/* @brief Returns number of bytes in cluster for the file. */
unsigned long TSTAUX_GetNumBytesInCluster(char *filename);

/* @brief Returns number of sectors in cluster for the file. */
unsigned long TSTAUX_GetNumSectorsInCluster(char *filename);

/* @brief Returns number of sectors in a stream cluster */
unsigned long TSTAUX_GetNumSectorsInStreamCluster(void);

/* @brief Calls XTVFS_CutFromHead with information derived from the parameters */
XTVFSSTATUS TSTAUX_CutFromHeadUL(
								xtvfsFile		handle,
								unsigned long	size,
								SIZE_UNIT		unit);

/* @brief Calls XTVFS_GetFreeContiguousBlocks with information derived from the parameters.
	[out] pSize - always in number of blocks received. Not affected by unit.
 */
XTVFSSTATUS TSTAUX_GetFreeBlocksUL(
								  xtvfsFile			handle,
								  unsigned long		size,
								  SIZE_UNIT			unit,
								  LBA*				pLba,
								  unsigned long		*pSize);

/* @brief Calls XTVFS_GetContiguousAllocatedBlocks with information derived from the parameters
	[out] pSize - always in number of blocks received. Not affected by unit.
 */
XTVFSSTATUS TSTAUX_GetAllocatedBlocksUL(
									   xtvfsFile		handle,
									   unsigned long	offset,
									   unsigned long	*pSize,
									   SIZE_UNIT		unit,
									   LBA*				lba);

/* @brief Calls XTVFS_SetSize with information derived from the parameters */
XTVFSSTATUS TSTAUX_SetSizeUL(
							xtvfsFile		handle,
							unsigned long	size,
							SIZE_UNIT		unit);

/* @brief Calls XTVFS_SetMaxOffset with information derived from the parameters */
XTVFSSTATUS TSTAUX_SetMaxOffsetUL(
								 xtvfsFile		handle,
								 unsigned long	size,
								 SIZE_UNIT		unit);


/* @brief initializes pSizeInfo with the parameters provided */ 
void TSTAUX_SetStreamFileSizeInfo(SIZE_UNIT						size_unit,
								  unsigned long					TotalWrittenBytes,
								  unsigned long					DeletedClusters,
								  unsigned long					MinOffset,
								  TSTAUX_STREAM_FILE_SIZE_INFO	*pSizeInfo);


/* @brief Verifies all size relate information. This includes:
Calculate 'File Size' = 'Total Written Bytes' - 'Deleted Clusters'
Calculate 'Allocated Size' = 'File Size' in blocks, rounded up to a cluster.
Calculate 'Safe Offset' = 'Total Written Bytes' - 2 clusters. If negative - set to zero.

Verifications performed:
- Use XTVFS_GFirst() to get xtvfsStatusObject. Test that fsize field of the returned struct equals 'File Size'.
- Use XTVFS_stat() to get XTVFSFileStatus. 
	Test that the st_size field of the returned struct equals 'Total Written Bytes'.
	Test that the st_blocks field of the returned struct equals 'Alocated Size'.
- If the 'Safe Offset' is not zero - test that it is equal to the value returned by XTVFS_GetSafeOffset().
- If it is zero - test that XTVFS_GetSafeOffset() returns BOF.

If byNameOnly is false perform also the following tests:
- Test that XTVFS_GetSize() returns 'File Size'
- Test that XTVFS_GetMaxOffset returns 'Total Written Bytes'
- Test that XTVFS_GetMinOffset returns 'Min Offset'
- Test that the DeletedClusters field of the finode equals the 'Deleted Clusters'

*/
int TSTAUX_VerifyStreamFileSizeInformation(xtvfsFile						handle,
										   char								*fileName,
										   TSTAUX_STREAM_FILE_SIZE_INFO		*pSizeInfo,
										   int								byNameOnly);

/*---------------------------------------------------------------------------*/
void MountUmount(char* mountDirectory);
/*!<
  \Description: Unmount and remount XTVFS. 
  \Parameters: 
      \- mountDirectory :in: Directory, to mount XTVFS
\*---------------------------------------------------------------------------*/

int DetermineMountDevice(char* mountDirectory, char* mountDevice);

/*!<
  \Description: for a given mounted Directory (e.g. /NDS), gets it mounted Device (e.g.  /dev/sda1). 
  \Parameters: 
      \- mountDirectory :in: Directory, which is mounted to XTVFS (e.g. /NDS)
      \- mountDevice  :out: Device, which is mounted to XTVFS (e.g.  /dev/sda1)

      return 1 if device was found else 0.
\*---------------------------------------------------------------------------*/

XTVFSSTATUS UnmountInternalDisc(char *PpartPath, int b_DiskExtracted);

/*---------------------------------------------------------------------------*/
XTVFSSTATUS TSTAUX_init_tests(INIT_TYPE init_type);
/*!<
  \Description: Used for initialization of the environment for running the tests.
  \Parameters: 
      \- init_type :in: type of init. Can be:
	E_INIT_TYPE_FULL,
	E_INIT_TYPE_NO_FORMAT,
	E_INIT_TYPE_NO_FORMAT_NO_MOUNT,
\return: status	  
\*---------------------------------------------------------------------------*/

XTVFSSTATUS TSTAUX_RemoveBlockFromXTVFSCache(int ppartno, XSECTOR blockno);
/*!<
  \Description: Free block from XTVFS cache
  \Parameters: 
      \- ppartno :in: ppart number of the partition
      \- blockno :in: block nuber to remove from XTVFS cache
\return: status	  
\*---------------------------------------------------------------------------*/

XTVFSSTATUS TSTAUX_init_tests_override_config(INIT_TYPE init_type);
/*!<
  \Description: override type of disk init
  \Parameters: 
      \- init_type :in: type to set
\return: status	  
\*---------------------------------------------------------------------------*/
int TSTAUX_IsDeviceMounted(char * drive_letter) ;
/*!<
  \Description: check if device is mounted
\*---------------------------------------------------------------------------*/
int TSTAUX_IsDeviceBound (char * drive_letter) ;
/*!<
  \Description: check if device is bounded
\*---------------------------------------------------------------------------*/

/* The following functions are implemented in test_auxiliaries.c which is not compiled for Fusion */
#ifndef FUSION 
int TSTAUX_allocate_big_file(char * name, long size_cl);
/*!<
  \Description: allocate big file
  \Parameters: 
      \- name :in: stram file to use for allocation
      \- size_cl :in: file allocation in clusters (cl = 1.5 MB)
\return: status	  
\*---------------------------------------------------------------------------*/
int TSTAUX_fill_2TB(void);
/*!<
  \Description: fill 2 TB (in a > 2 TB disk)
  \Parameters: 
\return: status	  
\*---------------------------------------------------------------------------*/
int TSTAUX_extent_type_by_config(void);
/*!<
  \Description: set extent type according to cunit innit tests config
  \Parameters: 
\return: status	  
\*---------------------------------------------------------------------------*/
XTVFSSTATUS TSTAUX_bind_format_by_config(int additional_format_spec);
/*!<
  \Description: bind and optionally format according to cunit init tests config
  \Parameters: 
      \- additional_format_spec :in:Can be LAYOUT_NO_FORMAT or 0
\return: status	  
\*---------------------------------------------------------------------------*/

XTVFSSTATUS TSTAUX_Rebind_format_by_config(int bFormat);
/*!<
  \Description: bind and optionally format according to cunit init tests config
  \Parameters: 
      \- bFormat :in: format disk/partition if 1
\return: status	  
\*---------------------------------------------------------------------------*/

char * TSTAUX_GetDeviceName_by_config(void);
char * TSTAUX_GetSecondaryDeviceName_by_config(void);
/*!<
  \Description: return name of device or partition used for init tests
  \Parameters: 
\return: pointer to name
\*---------------------------------------------------------------------------*/

void FreeZombies(void);                     

#endif
#endif /* H_TEST_AUXILIARIES*/
