/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Prototipes for functions used for XTVFS tests

  ===========================================================================
  VSS file:    $Workfile: XtvfsTest.h $    $Revision: 13 $
  VSS last change:    $Author: Ekoelewy $    $Date: 9/02/04 5:10p $    $Modtime: 8/30/04 11:59a $
  
\*****************************************************************************/


#ifndef _XTVFSTEST_H_
#define _XTVFSTEST_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvfsapi.h"
#if !(defined(FUSION) && defined(XTVFS_UNIT))
#include "xtvdisk.h"
#endif
#include "xdat.h"
#include "xsector.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XDAT_DEF_DRIVE_NO  0

typedef enum test_fat_type
{
	XFS_DFAT = 0,  
	XFS_VFAT = 1 
} TEST_FAT_TYPE;

typedef struct xtvfs_platform_config_params
{	/* XTVFS configuration parameters of the specific platform. 
	   The structure supports future changes by indicate the struct size that was allocated
	    by the caller, and the struct size that the function actually filled.
	   The only restriction is not to delete fields (just to add new ones). */
    int Struct_Size;		/* In/Out, the structure size (used to support future changes in the struct fields),
	                            including the Struct_Size field size */
    int Data_Stream_Ratio; 	/* The data partition size as percentage from the total disk space */
	int Data_Par_Add_Const;	/* The additional data partition constant size  (MBytes) */
    int DFAT_Size;		    /* The size of the data partition FAT cache memory buffer (sectors) */	
    int XFAT_Size;		    /* The size of the stream partition FAT cache memory buffer (sectors) */
    int STR_Write; 		    /* Maximum stream files opened for writing at the same time*/
    int STR_Read;		    /* Maximum stream files opened for reading at the same time */
    int STR_Cut; 		    /* Maximum stream files opened for chop / chop&save (including splitting) at the same time*/
    int STR_Divided;		/* Max str files which will be the result of chop&save action (new files) at the same time */
    int STR_Usb;            /* Maximum stream files opened for USB transfer at the same time */
    int STR_Spair;          /* Spair stream handles */
    int STR_Opened;		    /* The total stream files which can be opened at the same time WITHOUT the spairs */
    int STR_Max_Opened;     /* The total stream files which can be opened at the same time */
    int STR_Max_Linked;     /* The max number of opened instances of the same stream file at the same time */
    int EXT_Table_Size;     /* Extent table size */
    int Max_Opened_Files;   /* Maximum number of opened files at the same time (data & stream files) */
    int Buffers_Pool_Blocks;/* Number of blocks in the buffers' pool */
    int Del_Task_Priority;  /* Deletion task default priority */
    unsigned int	Del_Task_Sleep_Time;			/* Deletion task minimum sleep time between deletions (mSec) */ 
    unsigned int	Del_Task_Work_Time; 			/* Deletion task work time (mSec) */
    unsigned int	Del_Task_Cons_In_One_Time;		/* Deletion task number of consecutive clusters to clear before time checkings */
	int stream_hidden_clusters;	/* amount of hidden stream clusters in disk */
	int stream_hidden_space;/* amount of required hidden space (MBytes, 1M=1000^2Bytes) */
    int stream_total_released_clusters;	/* amount of the total released stream clusters from the hidden space in disk */
	int stream_total_released_space;    /* amount of the total released stream space (MBytes, 1M=1000^2Bytes) */
} XTVFS_Platform_Config_Params;

/* Detailed free space information of physical partition*/
typedef struct
{										/* Ppart free space information */
  XI64 PpartActualFreeSpace;			/* Ppart actual free space */
  XI64 PpartExpectedFreeSpace;          /* Ppart expected free space */
  XI64 PpartFreeSinglesSpace;           /* Ppart singles free clusters space */
  XI64 PpartHiddenSpace;				/* Ppart hidden space */
  XI64 PpartTotalReleasedSpace;			/* Ppart total released space */
  XI64 PpartTotalSpace;					/* Ppart total space */
}XTVFSDetailedSpaceInfo;

typedef enum _NOTIFY_EVENT
{
	E_STAGE_NO_EVENT = 0,
	E_EVENT_FORMAT_BEFORE_SETTING_LABEL,
	E_EVENT_FORMAT_AFTER_SETTING_LABEL		
} NOTIFY_EVENT;


/*===========================================================================*/
XTVFSSTATUS GetPlatformConfigParams (XTVFS_Platform_Config_Params *platformConfigParams);
/*!<
  \Description: Gets the configuration parameters of the specific platform.
                Note that when calling to the function, the first field in the structure must be set to indicate
		the maximum parameters that can be filled by the function to avoid memory corruption.
		The function will set the actual size of data it filled.
  \Parameters: 
      \- platformConfigParams             : in/out, pointer to the data structure.
	  \- platformConfigParams.Struct_Size : in,     The given strcut size.
	                                        out,    The returned struct size (how many fields were filled).
  \Returns: XTVFS_SUCCEED if everthing ok, other if error.
\*===========================================================================*/
void OfsSyncSwitch(int on);
/*!<
  \Description: Switch On/Off OTV/XTVFS files synchronization
  \Parameters: 
      \- on : if 1 - Switch On OTV/XTVFS files synchronization; 0 - Off 
  \Returns: 
\*===========================================================================*/
void FreeSpaceManager_Set_Preorder_size (int ppartno,unsigned long new_preorder_size);
/*!<
  \Description: Sets new_preorder_size for Free Space Manager of given p-part.
                (how many disk space it tries to leave between 2 recordings).
				ONLY FOR TESTING PURPOSES !!!!!
  \Parameters: 
    \- ppartno           : in, physical partition number  
	\- new_preorder_size : in, The new preorder size (in clusters).
  \Returns: None.
\*===========================================================================*/
unsigned long FreeSpaceManager_Get_Preorder_size (int ppartno);
/*!<
  \Description: Get the s_PreorderSize currently used by the Free Space Manager for the given p_part.
                (how many disk space it tries to leave between 2 recordings).
				ONLY FOR TESTING PURPOSES !!!!!
  \Parameters: 
    \- ppartno           : in, physical partition number  
  \Returns: Value of s_PreorderSize of given physical partition.
\*===========================================================================*/
int WaitFreeSpaceTaskEnd(char *PpartStr);
/*!<
  \Description: Wait for background deletion task finish.
  \Parameters: 
	\- PpartStr        : in, physical partition name

  \Returns: 1 on success, 0 on fail
\*===========================================================================*/
int DelTaskQueueFull(void);
/*!<
  \Description: Get the status of the Deletion task queue :
  \Returns: 
		\- 1 : If queue occupation is equal or above 90% from its full capacity.
		\- 0 : Otherwise,
\*===========================================================================*/
int GetMaxOpenedStreams(void);
/*!<
  \Description: 
  \Returns: Max number of opened stream files
\*===========================================================================*/
XTVFSSTATUS CompareExtFileWithFAT (char *PpartStr,char * StrFileName, int context);
/*!<
  \Description: Compares between the extent file (related to the specified stream
                file name), and the VFAT clusters' chain of the file.

                NOTE : THIS COMPARISON IS NOT ALLOWED WHILE RECORDING !!!!!
  \Parameters:
      \- PpartStr    : in,  physical partition name.
      \- StrFileName : in,  Stream file name.
	  \- context     : in,  Context handle.
  \Returns: XTVFS_SUCCEED if everthing ok and FAT and extent identical, other if error.
\*===========================================================================*/

/*===========================================================================*/
int CheckFreeSpaceListVsFAT (char *PpartStr);
/*!<
  \Description: Checks the free space list vs. the FAT :
                1. Validate that the free space list structure is correct.
                2. Validate that the free clusters in VFAT are marked free also in the list.
				3. Validate that the number of single clusters in the FAT is identical
				    to the single free clusters counter of free space manager.
				4. Validate the total space in free space manager is identical to the LPARTITION
				   data.

                DON'T USE THIS FUNCTION WHILE GETTING OR ADDING SPACE !!!!!
  \Parameters: 
	\- PpartStr        : in, physical partition name

  \Returns: 1 on success, 0 on fail
\*===========================================================================*/

/*===========================================================================*/
XTVFSSTATUS XTVFS_DetailedDiskFreeSpace(char* PpartPath, XTVFSDetailedSpaceInfo* ppartInfo);
/*!<
  \Description: Query stream partition detailed disk space
  \Parameters:
      \- PpartPath	 : in,  physical partition name ("A:" for example)
	  \- ppartInfo	 : out, detailed stream partition free space (see above struct's description)
  \Returns: if ok - XTVFS_SUCCEED, other value on error.
\*===========================================================================*/
/*===========================================================================*/
void XtvfsWriteProtectEnable(int enable);
/*!<
  \Description: enable/disable write protect mode
  \Parameters:
      \- enable		 : in,  new state
  \Returns: none
\*===========================================================================*/

/*===========================================================================*/
void XTVFS_perform_disk_surface_scan_2_precent(int diskno);
/*!<
  \Description: perfrom disk surface sacn of 2 percent of drive area looking for bad sectors
		Use XDAT to print messages about bad sectors found and the area it is belong to
		Abort if bad sectors count exceed a predefined limit
		Print summary of bad sectors in each area  at the end
		A message is printed after each scan of 1/1000 od surface, printing the throughput for the area
  \Parameters: 
	\- diskno : in :    Disk number
   \Returns: none
\*===========================================================================*/

/*===========================================================================*/
void XTVFS_perform_disk_surface_scan(int diskno);
/*!<
  \Description: perfrom disk surface sacn of  drive area looking for bad sectors
		Use XDAT to print messages about bad sectors found and the area it is belong to
		Abort if bad sectors count exceed a predefined limit
		Print summary of bad sectors in each area after data partition and at the end
		A message is printed after each scan of 1/1000 od surface, printing the throughput for the area
  \Parameters: 
	\- diskno : in :    Disk number
   \Returns: none
\*===========================================================================*/


/* XDAT functions */
/*===========================================================================*/
void Do_XDAT_post_init(int ppartno,XTVFSSTATUS ret);
/*!<
  \Description:do some checks after XTVFS_Init()
  \Parameters:
      \- ppartno	 : in, ppart number
      \- ret		 : in, XTVFS_Init() status
  \Returns: none
\*===========================================================================*/


/*===========================================================================*/
unsigned long report_fat_errors(int ppartno, XSECTOR lba, char *pScanBuffer, unsigned long  numOfSectors);
/*!<
  \Description: scan fat range and report
  \Parameters: 
	\-ppartno      : in, ppart number
	\-lba          : in, address of starting lba
	\- pScanBuffer : in, pointer to b uffer
	\-numOfSectors : in, number of sectors
   \Returns: number vof bad sectors
\*===========================================================================*/
#if !(defined(FUSION) && defined(XTVFS_UNIT))
/*============================================================================*/
int scan_FATs (char *fatName, LPARTITION *plpart, int *orig_copy_ok) ;
/*!<
  \Description: Checks the 2 copies of the specified FAT. 
  \Parameters:
    \- fatName      : in,  FAT name (to be printed in the report).
	\- plpart       : in,  Pointer to LPARTITION structure of the partition
	\- orig_copy_ok : out,   1 - if first copy is OK
				-1 - if bad sector is same relative address in both copies
				-0 -  otherwise 
				(pointer can be 0 if indication not required)
	\- finfo : out, pointer to _FATAreasInfo structure for addresses to be returned
  \Returns: Number of bad sectors in original copy 
\*===========================================================================*/

/*============================================================================*/
void report_FATs (TEST_FAT_TYPE fatType, LPARTITION *plpart, FATBADSECTORINFO *binfo) ;
/*!<
  \Description: Reports the LBA addresses of copies of the specified FAT and errors
  \Parameters:
    \- fatType      : in,  FAT type (to be printed in the report).
	\- plpart       : in,  Pointer to LPARTITION structure of the partition
	\- binfo        : in, pointer to _FATBadSectorInfo structure for erros to be returned
  \Returns: None
\*===========================================================================*/
#endif
/*============================================================================*/
void report_dir_data_area_locations (int ppartno) ;
/*!<
  \Description: Reports the LBA addresses of differnt areas in the specified FATs. 
  \Parameters:
	\- ppartno  : in : ppart number
  \Returns: None
\*===========================================================================*/
#if !(defined(FUSION) && defined(XTVFS_UNIT))
/*===========================================================================*/
void Scan_InitCriticalAreaErrors ( BADSECTORSINFO *bsinfo);
/*!<
  \Description: Initialize the  bad sector counters of each disk area. 
  \Parameters: 
	\-bsinfo: in,a structure contains the various error counter

  \Returns: none
\*===========================================================================*/
#endif
/*---------------------------------------------------------------------------*/
int is_VFAT_same_err(void);
/*!<
  \Description: Check if there are VFAT cross (same) errors.
  \Returns: 
	Number of cross errors
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
int is_HDD_Low_failed(void);
/*!<
  \Description: Check if XhDDLowxxx functions failed.
  \Returns: 
	1 if XhDDLowxxx functions failed
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
int is_DFAT_same_err(void);
/*!<
  \Description: Check if there are DFAT cross (same) errors.
  \Parameters: 
  \Returns: 
	Number of cross errors
\*---------------------------------------------------------------------------*/
void XTVFS_RoundHole(
			   const XI64*	offset,
			   const XI64*	numbytes,
			   XI64*		roundedOffset,
			   XI64*		roundedNumbytes
			   );

int ChainExtentCheck(xtvfsFile handle);

/**
	@brief General function for interupt code in the middle - for test purpose
	@param[in] currentEvent the current event to check if the code should return error

	@return  if the code should be interrupted in this event, retrun specific error that been set in SetCurrentEventReturnValue, 
			otherwise, return XTVFS_SUCCEED for let the code keep going
*/
XTVFSSTATUS TestNotifyEvent(NOTIFY_EVENT currentEvent);
void SetCurrentEventToStop(NOTIFY_EVENT currentEvent);
void ResetCurrentEventToStop(void);
/**
	Enable to set specific return value to be return by TestNotifyEvent() when the event occur.
	Default is XTVFS_ERROR.
	Remember to call ResetCurrentEventReturnValue() in the end.
*/
void SetCurrentEventReturnValue(XTVFSSTATUS returnValue);
void ResetCurrentEventReturnValue(void);


#endif  /* _XTVFSTEST_H_ */

