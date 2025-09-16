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

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef struct xtvfs_platform_config_params
{	/* XTVFS configuration parameters of the specific platform. 
	   The structure supports future changes by indicate the struct size that was allocated
	    by the caller, and the struct size that the function actually filled.
	   The only restriction is not to delete fields (just to add new ones). */
    int Struct_Size;		/* In/Out, the structure size (used to support future changes in the struct fields),
	                            including the Struct_Size field size */
    int Data_Stream_Ratio; 	/* The data partition size as percentage from the total disk space */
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
    int Del_Task_Sleep_Time;/* Deletion task minimum sleep time between deletions (mSec) */ 
    int Del_Task_Work_Time; /* Deletion task work time (mSec) */
    int Del_Task_Cons_In_One_Time; /* Deletion task number of consecutive clusters to clear before time checkings */
	int stream_hidden_clusters;	/* amount of hidden stream clusters in disk */
	int stream_hidden_space;/* amount of required hidden space (MBytes, 1M=1000^2Bytes) */
    int stream_total_released_clusters;	/* amount of the total released stream clusters from the hidden space in disk */
	int stream_total_released_space;    /* amount of the total released stream space (MBytes, 1M=1000^2Bytes) */
} XTVFS_Platform_Config_Params;

/* Detailed disk free space information */
typedef struct
{										/* Disk free space information */
  XI64 DiskActualFreeSpace;				/* Disk actual free space */
  XI64 DiskExpectedFreeSpace;           /* Disk expected free space */
  XI64 DiskFreeSinglesSpace;            /* Disk singles free clusters space */
  XI64 DiskHiddenSpace;					/* Disk hidden space */
  XI64 DiskTotalReleasedSpace;			/* Disk total released space */
  XI64 DiskTotalSpace;					/* Disk total space */
}XTVFSDetailedSpaceInfo;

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
void FreeSpaceManager_Set_Preorder_size (unsigned long new_preorder_size);
/*!<
  \Description: Sets new preorder_size for Free Space Manager 
                (how many disk space it tries to leave between 2 recordings).
				0 - if no preorder is required.
  \Parameters: 
	\- new_preorder_size : in, The new preorder size (in clusters).
  \Returns: None.
\*===========================================================================*/
unsigned long FreeSpaceManager_Get_Preorder_size (void);
/*!<
  \Description: Get the preorder_size currently used by the Free Space Manager 
                (how many disk space it tries to leave between 2 recordings).
  \Parameters: None.
  \Returns: Value of preorder_size.
\*===========================================================================*/
int WaitFreeSpaceTaskEnd(void);
/*!<
  \Description: Wait for background deletion task finish
  \Returns: 1 on success, 0 on fail
/*===========================================================================*/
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
XTVFSSTATUS CompareExtFileWithFAT (char * StrFileName, int context);
/*!<
  \Description: Compares between the extent file (related to the specified stream
                file name), and the VFAT clusters' chain of the file.

                NOTE : THIS COMPARISON IS NOT ALLOWED WHILE RECORDING !!!!!
  \Parameters:
      \- StrFileName : in,  Stream file name.
	  \- context     : in,  Context handle.
  \Returns: XTVFS_SUCCEED if everthing ok and FAT and extent identical, other if error.
\*===========================================================================*/
int CheckFreeSpaceListVsFAT (void);
/*!<
  \Description: Checks the free space list vs. the VFAT information.

                DON'T USE THIS FUNCTION WHILE GETTING OR ADDING SPACE !!!!!

  \Returns: 1 on success, 0 on fail
\*===========================================================================*/
XTVFSSTATUS XTVFS_DetailedDiskFreeSpace(char* drive, XTVFSDetailedSpaceInfo* diskInfo);
/*!<
  \Description: Query stream partition detailed disk space
  \Parameters:
      \- drive		 : in,  drive name ("A:" for example)
	  \- diskInfo	 : out, detailed stream partition disk free space (see above struct's description)
  \Returns: if ok - XTVFS_SUCCEED, other value on error.
\*===========================================================================*/

#endif  /* _XTVFSTEST_H_ */

