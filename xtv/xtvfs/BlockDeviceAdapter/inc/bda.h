/*****************************************************************************
*Filename: bda.h - super block functions
*
* Copyright Yoav Reshef , 2011, NDS Technologies Israel, Ltd., 2000
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
	Project:		XTV
	Module:		XTVFS
	Last changed by $Author: Yreshef $
****************************************************************************/

#ifndef _XTVFS_BDA_H_
#define _XTVFS_BDA_H_
#include "multiple_storage_device.h"


/*****************************************************************************\ 
  \Definitions 
\*****************************************************************************/ 


/*---------------------------------------------------------------------------*/
/*!<
	\Description: Allocates pDevice and initializes super block pointer.

	This function should be called by CMA before XTVFS_Bind is called

	\Parameters: 
		\- pSuperBlock : in : the super block
		\-pIndex: out: the index in the array of devices, needed by CMA to know driver letter

	\Returns: X_OK, or X_ERROR upon error.
*/	
/*---------------------------------------------------------------------------*/
XSTATUS BdaAllocDevice(struct super_block *pSuperBlock, int *pIndex);

/*---------------------------------------------------------------------------*/
/*!<
	\Description: Free device allocated by BdaAllocDevice.

	This function should be called by CMA only if an ERROR has occured after BdaAllocDevice
	was called.

	\Parameters: 
		\- index : in : the index into the array of devices

	\Returns: X_OK, or X_ERROR upon error.
*/
/*---------------------------------------------------------------------------*/
XSTATUS BdaFreeDevice(int index);

/*---------------------------------------------------------------------------*/
/*!<
	\Description: Returns the index (offset) of the given super block in the device array

	This function should be called by CMA.

	***** The assumption is that index = diskno *****

	\Parameters: 
		\- pSb : in : the super block

	\Returns: index if found and -1 if not.
*/	
/*---------------------------------------------------------------------------*/
int BDAGetIndexBySb(struct super_block *pSb);

/*---------------------------------------------------------------------------*/
/*!<
	\Description: Gets the super block pointer for the given index to device array

	***** The assumption is that index = diskno *****
	
	\Parameters: 
		\- index : in : the index in the device array. 
			
	\Returns: the super block pointer, or NULL upon error.
*/	
/*---------------------------------------------------------------------------*/
struct super_block * BdaGetSbByIndex(int index);
struct super_block * BdaGetSbByDevId(MSD_DEVICE_ID deviceId);


#endif  /* _XTVFS_BDA_H_ */






