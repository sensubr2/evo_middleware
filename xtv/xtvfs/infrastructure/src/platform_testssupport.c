/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvfs.h"
#include "xtvfstest.h"
#include "xporting.h"
#include "xtvfsdeltask.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define UPDATE_SIZES(a,b)	a = a - sizeof(int); b = b + sizeof(int);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

extern const int g_StreamAllocationUnit; /* number of sector in each stream cluster */

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
XTVFSSTATUS GetPlatformConfigParams (XTVFS_Platform_Config_Params *platformConfigParams)
{
	unsigned int   givenStructSize;          /* The size of the struct allocated by the caller. 
						             Writing beyind this size == memory corruption */
	int accumulateStructSize = 0; /* The accumulate size of the fields the routine set (for the case
								      the allocated structure is bigger than needed) */

	XDBG_Printf ("OB@NDS : GetPlatformConfigParams started, given struct size = %d\n",platformConfigParams->Struct_Size);

	givenStructSize = ((unsigned int )platformConfigParams->Struct_Size) - sizeof(int); /* without the size field */

	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->Data_Stream_Ratio = DATA_STREAM_RATIO;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->Data_Par_Add_Const = ADD_CONST_DATA_PAR_SIZE;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->DFAT_Size = DFAT_SIZE;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->XFAT_Size = XFAT_SIZE;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->STR_Write = STR_WRITE;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->STR_Read = STR_READ;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->STR_Cut = STR_CUT;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->STR_Divided = STR_DIVIDED;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->STR_Usb = STR_USB;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->STR_Spair = STR_SPAIR;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->STR_Opened = STR_OPENED;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->STR_Max_Opened = STR_MAX_OPENED;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->STR_Max_Linked = STR_MAX_LINKED;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->EXT_Table_Size = EXT_TABLE_SIZE;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->Max_Opened_Files = MAX_OPENED_FILES;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->Buffers_Pool_Blocks = BUFFERS_POOL_BLOCKS;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->Del_Task_Priority = DEL_TASK_PRIORITY;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->Del_Task_Sleep_Time = DEL_TASK_SLEEP_TIME_BETWEEN_DEL;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->Del_Task_Work_Time = DEL_TASK_WORK_TIME;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if (givenStructSize >= sizeof(int) ) {
		platformConfigParams->Del_Task_Cons_In_One_Time = (unsigned int)(DelTaskGetMinClusters());
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	/* hidden space support */
	if ( givenStructSize >= sizeof(int) ) {
		platformConfigParams->stream_hidden_clusters = (int) STREAM_HIDDEN_CLUSTERS;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if ( givenStructSize >= sizeof(int) ) {
		platformConfigParams->stream_hidden_space = STREAM_HIDDEN_SPACE;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	/* total released space support */
	if ( givenStructSize >= sizeof(int) ) {
		platformConfigParams->stream_total_released_clusters = (int) STREAM_TOTAL_RELEASED_CLUSTERS;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}
	if ( givenStructSize >= sizeof(int) ) {
		platformConfigParams->stream_total_released_space = STREAM_TOTAL_RELEASED_SPACE;
		UPDATE_SIZES(givenStructSize, accumulateStructSize)
	}

	platformConfigParams->Struct_Size = accumulateStructSize + sizeof (int); /* Add the structure size field */

	XDBG_Printf ("OB@NDS : GetPlatformConfigParams finished, accumulateStructSize = %d\n",platformConfigParams->Struct_Size);

	return XTVFS_SUCCEED;
}



